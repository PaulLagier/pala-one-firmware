// The simulated device. Implements the sim:: platform API the fake Arduino
// core calls, on top of a Frontend that supplies time, input and a screen.
#include "device.h"

#include <cstdio>
#include <cstring>
#include <unistd.h>

namespace sim {

DeepSleep::~DeepSleep() = default;
Restart::~Restart() = default;

namespace {

Options g_opt;
Frontend* g_fe = nullptr;
Stats g_stats;

uint64_t g_bootUs = 0;
Wake g_wake = Wake::PowerOn;

bool g_pinLow = false;          // button pulls the pin LOW when pressed
void (*g_isr)() = nullptr;
bool g_irqOn = true;
bool g_isrPending = false;
uint64_t g_pendingEdgeT = 0;
bool g_inIsr = false;
uint64_t g_isrNow = 0;          // esp_timer value while the ISR runs
bool g_inTick = false;
bool g_powerCycle = false;

uint8_t g_frame[kPanelW * kPanelH];

void runIsr(uint64_t edgeT) {
  if (!g_isr || g_inIsr) return;
  // The device's ISR runs at the moment of the edge; ours runs when the
  // firmware next yields. Report the edge's own time to it so the click
  // classifier sees the real press/release timing.
  g_inIsr = true;
  g_isrNow = edgeT;
  g_isr();
  g_inIsr = false;
}

}  // namespace

void checkPowerCycle() {
  if (g_powerCycle) {
    g_powerCycle = false;
    throw Restart();
  }
}

// ---------------------------------------------------------------------------
//  Host API
// ---------------------------------------------------------------------------
void configure(const Options& o, Frontend* fe) {
  g_opt = o;
  g_fe = fe;
}
Frontend* frontend() { return g_fe; }
const Stats& stats() { return g_stats; }

void beginBoot(Wake cause) {
  g_bootUs = g_fe->now();
  g_wake = cause;
  g_isr = nullptr;
  g_irqOn = true;
  g_isrPending = false;
  g_stats.boots++;
  g_fe->onState("awake");
}

void detachFirmware() {
  g_isr = nullptr;
  g_isrPending = false;
}

void applyEdge(const Edge& e) {
  g_pinLow = e.pressed;
  if (!g_isr) return;
  if (g_irqOn) runIsr(e.t);
  else { g_isrPending = true; g_pendingEdgeT = e.t; }
}

bool buttonDown() { return g_pinLow; }
void requestPowerCycle() { g_powerCycle = true; }
const uint8_t* lastFrame() { return g_frame; }
void restorePanel(const uint8_t* ink) {
  std::memcpy(g_frame, ink, sizeof g_frame);
  g_fe->present(g_frame, false);
}

// ---------------------------------------------------------------------------
//  Platform API (called from the firmware module)
// ---------------------------------------------------------------------------
uint64_t rtcUs() { return g_fe->now(); }

uint64_t sinceBootUs() {
  if (g_inIsr) return g_isrNow - g_bootUs;
  return g_fe->now() - g_bootUs;
}

void sleepFor(uint64_t us) {
  uint64_t until = g_fe->now() + us;
  Edge e;
  while (g_fe->wait(until, e)) applyEdge(e);
  checkPowerCycle();
}

bool lightSleep(uint64_t us, bool wakeOnLow) {
  if (wakeOnLow && g_pinLow) return true;
  g_fe->onState("light sleep");
  uint64_t until = g_fe->now() + us;
  Edge e;
  bool woke = false;
  while (g_fe->wait(until, e)) {
    applyEdge(e);
    if (wakeOnLow && g_pinLow) { woke = true; break; }
  }
  g_fe->onState("awake");
  checkPowerCycle();
  return woke;
}

void tick() {
  if (g_inTick || g_inIsr) return;
  g_inTick = true;
  Edge e;
  while (g_fe->poll(e)) applyEdge(e);
  g_inTick = false;
  checkPowerCycle();
}

int digitalRead(uint8_t pin) {
  if (pin == 0) return g_pinLow ? 0 : 1;  // BTN, active low
  return 0;
}

void attachInterrupt(uint8_t pin, void (*isr)(), int) {
  if (pin == 0) g_isr = isr;
}

void interruptsEnabled(bool on) {
  g_irqOn = on;
  if (on && g_isrPending) {
    g_isrPending = false;
    runIsr(g_pendingEdgeT);
  }
}

void panelPresent(const uint8_t* ink, bool full) {
  std::memcpy(g_frame, ink, sizeof g_frame);
  (full ? g_stats.fullRefreshes : g_stats.fastRefreshes)++;
  g_fe->present(g_frame, full);
  // update() blocks on the panel's busy line.
  uint32_t ms = full ? g_opt.fullRefreshMs : g_opt.fastRefreshMs;
  if (ms) sleepFor((uint64_t)ms * 1000);
}

Wake wakeCause() { return g_wake; }
void setWakeCause(Wake w) { g_wake = w; }

const std::string& fsRoot() { return g_opt.fsRoot; }
const std::string& nvsRoot() { return g_opt.nvsRoot; }
uint32_t batteryMilliVolts() { return g_opt.batteryMv; }
uint32_t randomSeed() { return g_opt.seed; }
int httpPort() { return g_opt.httpPort; }
bool httpPublic() { return g_opt.httpPublic; }

void log(const char* s, size_t n) {
  if (!g_opt.quiet) (void)!::write(2, s, n);
}

}  // namespace sim
