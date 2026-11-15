// Two-tank aquarium auto top-off -- WiFi MONITOR (ESP32 DevKit V1, 30-pin)
//
// The ESP32 never controls the pumps. Each tank has two XKC-Y25-NPN sensors that drive
// relays directly (FILL relay and HIGH relay in series with the pump), so filling works
// with this board unplugged. This firmware only reads the same sensor lines through
// Schottky taps and reports status + alerts at http://tank-ato.local
//
// Same software stack as the fish feeder: WiFiManager setup portal, WebServer + JSON API,
// mDNS, ArduinoOTA, Preferences, NTP local time.
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <time.h>
#include "alerts.h"
#include "web_page.h"

static const char *HOSTNAME = "tank-ato";

// Sensor taps: ESP32 GPIO ──|<── XKC OUT (Schottky, cathode toward the sensor), internal pull-up.
// Sensor MODE wire set so OUT pulls LOW when the sensor sees NO water:
//   GPIO LOW = sensor DRY, GPIO HIGH = sensor WET (or dead / unplugged).
static const int PIN_A_FILL = 32;
static const int PIN_A_HIGH = 33;
static const int PIN_B_FILL = 25;
static const int PIN_B_HIGH = 26;
static const int PIN_RES    = 27;   // reservoir sensor near the bottom of the bucket (optional)
static const int PIN_LED    = 2;    // on-board LED: slow blink = alert, fast blink = no WiFi

static const int LOG_N = 20;

// ---------------- persisted settings ----------------
struct Settings {
  uint8_t  version;
  uint8_t  hasReservoir;    // 0 = no reservoir sensor fitted
  uint16_t mlPerMin;        // measured pump rate
  uint16_t maxFillS;        // fill-too-long alert threshold
  uint16_t chatterEdges;    // FILL edges per hour that count as chatter
  char     tz[48];          // POSIX TZ string
};
// log codes: 0 boot, 1 fill done (val = seconds), 2 alert raised (val = alert bit), 3 alert cleared
struct LogEntry { uint32_t t; uint8_t code; uint8_t tank; uint16_t val; };

static Settings S;
static LogEntry LOGB[LOG_N];
static uint8_t logHead = 0, logCount = 0;
static Preferences prefs;
static bool logDirty = false;

static void saveSettings() { prefs.putBytes("s", &S, sizeof(S)); }
static void saveLog() {
  prefs.putBytes("log", LOGB, sizeof(LOGB));
  prefs.putUChar("lh", logHead); prefs.putUChar("lc", logCount);
}

static void loadAll() {
  prefs.begin("tankato", false);
  if (prefs.getBytes("s", &S, sizeof(S)) != sizeof(S) || S.version != 1) {
    memset(&S, 0, sizeof(S));
    S.version = 1; S.hasReservoir = 1; S.mlPerMin = 100; S.maxFillS = 300; S.chatterEdges = 40;
    strncpy(S.tz, "UTC0", sizeof(S.tz) - 1);
    saveSettings();
  }
  if (prefs.getBytes("log", LOGB, sizeof(LOGB)) == sizeof(LOGB)) {
    logHead = prefs.getUChar("lh", 0) % LOG_N;
    int lc = prefs.getUChar("lc", 0);
    logCount = lc > LOG_N ? LOG_N : lc;
  }
}

static bool timeValid() { return time(nullptr) > 1700000000; }
static uint32_t dayKey(const tm &t) { return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; }

static void addLog(uint8_t code, uint8_t tank, uint16_t val) {
  LOGB[logHead] = {timeValid() ? (uint32_t)time(nullptr) : 0, code, tank, val};
  logHead = (logHead + 1) % LOG_N;
  if (logCount < LOG_N) logCount++;
  logDirty = true;            // written to flash at most once a minute (see loop)
}

// ---------------- monitor state ----------------
struct TankIO { const char *name; int pinFill, pinHigh; ato::Debounce dFill, dHigh; ato::Tank t; uint8_t alerts; };
static TankIO tanks[2] = {
  {"Tank A", PIN_A_FILL, PIN_A_HIGH, {}, {}, {}, 0},
  {"Tank B", PIN_B_FILL, PIN_B_HIGH, {}, {}, {}, 0},
};
static ato::Debounce dRes;
static ato::Held resHeld;
static bool resEmpty = false;
static uint8_t latched = 0;          // every alert seen since the last "acknowledge"
static uint32_t lastDayKey = 0, hourStart = 0;

static ato::Limits limits() { return {(uint32_t)S.maxFillS * 1000UL, S.chatterEdges}; }
static bool sensorDry(int pin) { return digitalRead(pin) == LOW; }

static uint8_t anyAlerts() {
  uint8_t a = tanks[0].alerts | tanks[1].alerts;
  if (resEmpty) a |= ato::A_RES_EMPTY;
  return a;
}

static void sample() {
  uint32_t now = millis();
  ato::Limits L = limits();
  for (int i = 0; i < 2; i++) {
    TankIO &k = tanks[i];
    bool fill = k.dFill.update(sensorDry(k.pinFill), now);
    bool high = k.dHigh.update(sensorDry(k.pinHigh), now);
    ato::TankEvent ev = k.t.update(fill, high, now);
    if (ev.ended) addLog(1, i, (uint16_t)min<uint32_t>(ev.runMs / 1000, 0xFFFF));
    uint8_t a = k.t.alerts(now, L);
    uint8_t rise = a & ~k.alerts, fall = k.alerts & ~a;
    for (int b = 0; b < ato::N_ALERTS; b++) {
      if (rise & (1 << b)) addLog(2, i, 1 << b);
      if (fall & (1 << b)) addLog(3, i, 1 << b);
    }
    k.alerts = a;
    latched |= a;
  }
  bool r = S.hasReservoir && resHeld.update(dRes.update(sensorDry(PIN_RES), now), now, ato::RES_EMPTY_MS);
  if (r != resEmpty) addLog(r ? 2 : 3, 2, ato::A_RES_EMPTY);
  resEmpty = r;
  if (r) latched |= ato::A_RES_EMPTY;

  if (now - hourStart >= 3600000UL) { hourStart = now; for (auto &k : tanks) k.t.rollHour(); }
  if (timeValid()) {
    time_t tn = time(nullptr); tm t; localtime_r(&tn, &t);
    uint32_t dk = dayKey(t);
    if (lastDayKey && dk != lastDayKey) for (auto &k : tanks) k.t.rollDay(now);
    lastDayKey = dk;
  }
}

static void led() {
  uint32_t ms = millis();
  bool on;
  if (WiFi.status() != WL_CONNECTED) on = (ms / 125) % 2;      // fast blink: no WiFi
  else if (anyAlerts() || latched) on = (ms / 600) % 2;        // slow blink: alert
  else on = false;
  digitalWrite(PIN_LED, on ? HIGH : LOW);
}

// ---------------- web ----------------
static WebServer server(80);
static WiFiManager wm;

static void sendJson(JsonDocument &doc, int code = 200) {
  String out; serializeJson(doc, out);
  server.send(code, "application/json", out);
}
static void ok(const char *msg = "ok") {
  JsonDocument d; d["ok"] = true; d["msg"] = msg; sendJson(d);
}
static void bad(const char *msg) {
  JsonDocument d; d["ok"] = false; d["msg"] = msg; sendJson(d, 400);
}
static bool parseBody(JsonDocument &doc) {
  if (!server.hasArg("plain")) return false;
  return deserializeJson(doc, server.arg("plain")) == DeserializationError::Ok;
}
static void alertNames(JsonArray arr, uint8_t bits) {
  for (int b = 0; b < ato::N_ALERTS; b++) if (bits & (1 << b)) arr.add(ato::ALERT_NAMES[b]);
}

static void handleStatus() {
  JsonDocument d;
  uint32_t now = millis();
  d["now"] = timeValid() ? (uint32_t)time(nullptr) : 0;
  d["uptimeS"] = now / 1000;
  JsonArray ta = d["tanks"].to<JsonArray>();
  for (auto &k : tanks) {
    JsonObject o = ta.add<JsonObject>();
    o["name"] = k.name;
    o["fillDry"] = k.dFill.stable;
    o["highDry"] = k.dHigh.stable;
    o["running"] = k.t.running;
    o["runS"] = k.t.currentRunMs(now) / 1000;
    o["fillsToday"] = k.t.fillsToday;
    uint32_t rt = k.t.runtimeTodayMs(now);
    o["minutesToday"] = rt / 60000.0;
    o["mlToday"] = ato::mlFor(rt, S.mlPerMin);
    o["edgesLastHour"] = k.t.edgesLastHour;
    alertNames(o["alerts"].to<JsonArray>(), k.alerts);
  }
  JsonObject r = d["reservoir"].to<JsonObject>();
  r["fitted"] = (bool)S.hasReservoir;
  r["empty"] = resEmpty;
  alertNames(d["latched"].to<JsonArray>(), latched);
  JsonObject s = d["settings"].to<JsonObject>();
  s["tz"] = S.tz; s["mlPerMin"] = S.mlPerMin; s["maxFillS"] = S.maxFillS;
  s["chatterEdges"] = S.chatterEdges; s["hasReservoir"] = (bool)S.hasReservoir;
  JsonArray la = d["log"].to<JsonArray>();
  static const char *CODE[] = {"boot", "fill", "alert", "cleared"};
  static const char *WHO[] = {"Tank A", "Tank B", "Reservoir", ""};
  for (int i = 0; i < logCount; i++) {
    const LogEntry &e = LOGB[(logHead - 1 - i + LOG_N) % LOG_N];
    JsonObject o = la.add<JsonObject>();
    o["t"] = e.t; o["what"] = CODE[e.code < 4 ? e.code : 0]; o["who"] = WHO[e.tank < 4 ? e.tank : 3];
    if (e.code == 1) o["s"] = e.val;
    if (e.code >= 2) for (int b = 0; b < ato::N_ALERTS; b++) if (e.val == (1 << b)) o["alert"] = ato::ALERT_NAMES[b];
  }
  d["ip"] = WiFi.localIP().toString();
  d["rssi"] = WiFi.RSSI();
  sendJson(d);
}

static void handleSettings() {
  JsonDocument b;
  if (!parseBody(b)) return bad("bad json");
  if (b["mlPerMin"].is<int>())     { int v = b["mlPerMin"];     if (v < 1 || v > 5000) return bad("mlPerMin 1-5000");  S.mlPerMin = v; }
  if (b["maxFillS"].is<int>())     { int v = b["maxFillS"];     if (v < 30 || v > 3600) return bad("maxFillS 30-3600"); S.maxFillS = v; }
  if (b["chatterEdges"].is<int>()) { int v = b["chatterEdges"]; if (v < 4 || v > 1000) return bad("chatterEdges 4-1000"); S.chatterEdges = v; }
  if (b["hasReservoir"].is<bool>()) S.hasReservoir = b["hasReservoir"].as<bool>() ? 1 : 0;
  if (b["tz"].is<const char *>()) {
    const char *tz = b["tz"];
    if (!*tz || strlen(tz) >= sizeof(S.tz)) return bad("tz too long");
    strncpy(S.tz, tz, sizeof(S.tz) - 1); S.tz[sizeof(S.tz) - 1] = 0;
    setenv("TZ", S.tz, 1); tzset();
  }
  saveSettings();
  ok("settings saved");
}

static void setupWeb() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", INDEX_HTML); });
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/ack", HTTP_POST, []() { latched = anyAlerts(); ok("acknowledged"); });   // keep only live alerts
  server.on("/api/log/clear", HTTP_POST, []() { logHead = logCount = 0; saveLog(); ok("log cleared"); });
  server.on("/api/wifi/reset", HTTP_POST, []() {
    ok("WiFi credentials erased - rebooting into setup AP");
    delay(500); wm.resetSettings(); ESP.restart();
  });
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
  server.begin();
}

// ---------------- setup / loop ----------------
void setup() {
  Serial.begin(115200);
  for (int p : {PIN_A_FILL, PIN_A_HIGH, PIN_B_FILL, PIN_B_HIGH, PIN_RES}) pinMode(p, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  loadAll();
  addLog(0, 3, 0);
  saveLog(); logDirty = false;

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(0);
  if (wm.autoConnect("TankATO-Setup")) Serial.println("WiFi connected: " + WiFi.localIP().toString());
  else Serial.println("Setup portal running: join WiFi 'TankATO-Setup'");

  configTzTime(S.tz, "pool.ntp.org", "time.nist.gov");
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  ArduinoOTA.setHostname(HOSTNAME);
#ifdef OTA_PASSWORD
  ArduinoOTA.setPassword(OTA_PASSWORD);
#endif
  ArduinoOTA.begin();
  setupWeb();
  hourStart = millis();
}

void loop() {
  wm.process();
  server.handleClient();
  ArduinoOTA.handle();
  static uint32_t lastSample = 0;
  if (millis() - lastSample >= 50) { lastSample = millis(); sample(); led(); }
  static uint32_t lastLogSave = 0;
  if (logDirty && millis() - lastLogSave >= 60000) { lastLogSave = millis(); logDirty = false; saveLog(); }
  delay(2);
}
