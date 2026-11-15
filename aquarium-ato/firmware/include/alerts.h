#pragma once
// Tank ATO monitor: pure alert / statistics logic (no Arduino calls).
// Everything is a function of debounced sensor states and a millisecond clock,
// so it runs unchanged on the host:  see test/test_alerts/test_alerts.cpp
//
// The ESP32 NEVER controls the pumps. The pumps are switched by the relays,
// and each pump runs exactly when both of its sensors read DRY:
//   FILL sensor (at the water line) dry  AND  HIGH sensor (½" above) dry.
// So "pump running" is inferred, not measured.
#include <stdint.h>

namespace ato {

// alert bits
enum : uint8_t {
  A_FILL_LONG = 1 << 0,   // pump has run longer than maxFillMs (stuck fill, empty reservoir, kinked tube)
  A_HIGH_TRIP = 1 << 1,   // HIGH sensor reads wet (or is dead): the backup is what stopped the pump
  A_DISAGREE  = 1 << 2,   // HIGH wet while FILL (lower) dry: physically impossible -> a sensor has failed
  A_CHATTER   = 1 << 3,   // FILL sensor toggling too often (ripple at the sensor)
  A_RES_EMPTY = 1 << 4,   // reservoir sensor reads dry
};
static const int N_ALERTS = 5;
static const char *const ALERT_NAMES[N_ALERTS] = {
  "fill too long", "high sensor tripped", "sensor disagreement", "fill sensor chatter", "reservoir empty"};

static const uint32_t HIGH_TRIP_MS  = 10000;   // HIGH must read wet this long
static const uint32_t DISAGREE_MS   = 30000;
static const uint32_t RES_EMPTY_MS  = 10000;
static const uint32_t DEBOUNCE_MS   = 500;

struct Limits {
  uint32_t maxFillMs;          // default 300000 (5 min)
  uint16_t chatterEdges;       // FILL edges per hour that count as chatter (default 40 = 20 on/off)
};

// raw input -> stable input after it has held for DEBOUNCE_MS
struct Debounce {
  bool stable = false, cand = false, seeded = false;
  uint32_t since = 0;
  bool update(bool raw, uint32_t now) {
    if (!seeded) { seeded = true; stable = cand = raw; since = now; return stable; }
    if (raw != cand) { cand = raw; since = now; }
    else if (cand != stable && now - since >= DEBOUNCE_MS) stable = cand;
    return stable;
  }
};

// true once cond has held continuously for ms
struct Held {
  bool on = false; uint32_t since = 0;
  bool update(bool cond, uint32_t now, uint32_t ms) {
    if (!cond) { on = false; return false; }
    if (!on) { on = true; since = now; }
    return now - since >= ms;
  }
};

struct TankEvent {
  bool started = false;
  bool ended = false;
  uint32_t runMs = 0;          // length of the fill that just ended
};

struct Tank {
  bool running = false;
  uint32_t runStart = 0;       // start of the current fill
  uint32_t segStart = 0;       // start of the part of the current fill counted in "today"
  uint32_t runMsToday = 0;     // finished run time today (excludes the current segment)
  uint16_t fillsToday = 0;
  uint16_t edgesThisHour = 0, edgesLastHour = 0;
  bool lastFill = false, seeded = false;
  Held highWet, disagree;
  bool highTrip = false, disagreeOn = false;

  TankEvent update(bool fillDry, bool highDry, uint32_t now) {
    TankEvent ev;
    if (!seeded) { seeded = true; lastFill = fillDry; }
    else if (fillDry != lastFill) {
      lastFill = fillDry;
      if (edgesThisHour < 0xFFFF) edgesThisHour++;
    }
    bool run = fillDry && highDry;
    if (run && !running) {
      running = true; runStart = segStart = now;
      if (fillsToday < 0xFFFF) fillsToday++;
      ev.started = true;
    } else if (!run && running) {
      running = false;
      runMsToday += now - segStart;
      ev.ended = true; ev.runMs = now - runStart;
    }
    highTrip   = highWet.update(!highDry, now, HIGH_TRIP_MS);
    disagreeOn = disagree.update(fillDry && !highDry, now, DISAGREE_MS);
    return ev;
  }

  uint32_t currentRunMs(uint32_t now) const { return running ? now - runStart : 0; }
  uint32_t runtimeTodayMs(uint32_t now) const { return runMsToday + (running ? now - segStart : 0); }

  uint8_t alerts(uint32_t now, const Limits &L) const {
    uint8_t a = 0;
    if (running && now - runStart >= L.maxFillMs) a |= A_FILL_LONG;
    if (highTrip) a |= A_HIGH_TRIP;
    if (disagreeOn) a |= A_DISAGREE;
    // chatter: last full hour, or already over the limit in the current hour
    if (edgesLastHour > L.chatterEdges || edgesThisHour > L.chatterEdges) a |= A_CHATTER;
    return a;
  }

  void rollHour() { edgesLastHour = edgesThisHour; edgesThisHour = 0; }
  void rollDay(uint32_t now) {   // local midnight
    runMsToday = 0; fillsToday = running ? 1 : 0;   // a fill spanning midnight counts for the new day
    if (running) segStart = now;
  }
};

// millilitres pumped for a run time, given the measured pump rate
inline uint32_t mlFor(uint32_t ms, uint16_t mlPerMin) {
  return (uint32_t)(((uint64_t)ms * mlPerMin + 30000) / 60000);
}

}  // namespace ato
