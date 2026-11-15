// Host-side check of include/alerts.h (plain C++, needs any g++/clang):
//   g++ -std=c++17 -Iinclude test/test_alerts/test_alerts.cpp -o test_alerts && ./test_alerts
#include <cstdio>
#include "alerts.h"
using namespace ato;

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s (line %d)\n", msg, __LINE__); fails++; } } while (0)

static const Limits L = {300000, 40};

int main() {
  // ---- debounce ----
  {
    Debounce d; uint32_t t = 0;
    CHECK(d.update(false, t) == false, "seed");
    CHECK(d.update(true, t += 100) == false, "not yet");
    CHECK(d.update(false, t += 100) == false, "glitch rejected");
    d.update(true, t += 10);
    CHECK(d.update(true, t += 499) == false, "499 ms not enough");
    CHECK(d.update(true, t += 1) == true, "500 ms accepted");
  }
  // ---- normal fill: counts, runtime, no alerts ----
  {
    Tank k; uint32_t t = 1000;
    k.update(false, true, t);                         // water OK
    CHECK(!k.running && k.alerts(t, L) == 0, "idle no alerts");
    TankEvent e = k.update(true, true, t += 60000);   // level drops -> pump runs
    CHECK(e.started && k.running && k.fillsToday == 1, "fill starts");
    e = k.update(false, true, t += 90000);            // 90 s later the fill sensor is wet
    CHECK(e.ended && e.runMs == 90000 && !k.running, "fill ends after 90 s");
    CHECK(k.runtimeTodayMs(t) == 90000, "runtime today");
    CHECK(mlFor(k.runtimeTodayMs(t), 100) == 150, "90 s at 100 ml/min = 150 ml");
    CHECK(k.alerts(t, L) == 0, "normal fill raises nothing");
  }
  // ---- fill too long ----
  {
    Tank k; uint32_t t = 0;
    k.update(true, true, t);
    CHECK(k.running, "running from boot");
    k.update(true, true, t += 299999);
    CHECK(!(k.alerts(t, L) & A_FILL_LONG), "not yet long");
    k.update(true, true, t += 1);
    CHECK(k.alerts(t, L) & A_FILL_LONG, "5 min -> fill too long");
    k.update(false, true, t += 1000);
    CHECK(!(k.alerts(t, L) & A_FILL_LONG), "clears when fill stops");
  }
  // ---- HIGH tripped (both sensors wet = water above the fill line) ----
  {
    Tank k; uint32_t t = 0;
    k.update(false, false, t);
    k.update(false, false, t += 9999);
    CHECK(!(k.alerts(t, L) & A_HIGH_TRIP), "high trip needs 10 s");
    k.update(false, false, t += 1);
    CHECK(k.alerts(t, L) & A_HIGH_TRIP, "high trip after 10 s");
    CHECK(!(k.alerts(t, L) & A_DISAGREE), "both wet is not a disagreement");
    CHECK(!k.running, "pump off when high wet");
  }
  // ---- disagreement: high wet, fill dry ----
  {
    Tank k; uint32_t t = 0;
    k.update(true, false, t);
    CHECK(!k.running, "pump blocked by high sensor");
    k.update(true, false, t += 30000);
    uint8_t a = k.alerts(t, L);
    CHECK((a & A_DISAGREE) && (a & A_HIGH_TRIP), "disagreement + high trip");
    k.update(true, false, t += 1);
  }
  // ---- chatter ----
  {
    Tank k; uint32_t t = 0;
    k.update(false, true, t);
    for (int i = 0; i < 40; i++) k.update(i % 2 == 0, true, t += 2000);
    CHECK(k.edgesThisHour == 40 && !(k.alerts(t, L) & A_CHATTER), "40 edges is the limit");
    k.update(true, true, t += 2000);
    CHECK(k.alerts(t, L) & A_CHATTER, "41st edge -> chatter");
    k.rollHour();
    CHECK(k.alerts(t, L) & A_CHATTER, "still flagged for the next hour");
    k.rollHour();
    CHECK(!(k.alerts(t, L) & A_CHATTER), "clears after a quiet hour");
  }
  // ---- midnight while filling ----
  {
    Tank k; uint32_t t = 0;
    k.update(false, true, t);
    k.update(true, true, t += 1000);
    k.update(true, true, t += 30000);
    k.rollDay(t);
    CHECK(k.fillsToday == 1 && k.runtimeTodayMs(t) == 0, "midnight resets, running fill carried");
    TankEvent e = k.update(false, true, t += 20000);
    CHECK(e.runMs == 50000 && k.runtimeTodayMs(t) == 20000, "run split across midnight");
  }
  // ---- millis() wrap ----
  {
    Tank k; uint32_t t = 0xFFFFFFFFu - 5000;
    k.update(false, true, t);
    k.update(true, true, t += 1000);
    TankEvent e = k.update(false, true, t += 10000);   // wraps past 0
    CHECK(e.runMs == 10000, "run length survives millis wrap");
  }
  // ---- Held ----
  {
    Held h; uint32_t t = 0;
    CHECK(!h.update(true, t, RES_EMPTY_MS), "held start");
    CHECK(!h.update(false, t += 9000, RES_EMPTY_MS), "reset");
    CHECK(!h.update(true, t += 1, RES_EMPTY_MS), "restart");
    CHECK(h.update(true, t += 10000, RES_EMPTY_MS), "held 10 s");
  }

  if (fails) { std::printf("%d check(s) FAILED\n", fails); return 1; }
  std::printf("all alert checks passed\n");
  return 0;
}
