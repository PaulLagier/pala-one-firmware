// Host side of the simulated device: what the front ends and the runner see.
#ifndef PALA_SIM_DEVICE_H
#define PALA_SIM_DEVICE_H

#include <cstdint>
#include <string>
#include <vector>

#include "sim_platform.h"

namespace sim {

struct Edge {
  uint64_t t;    // rtc µs
  bool pressed;  // button down (pin LOW)
};

// Where time and input come from, and where frames go.
//
// The interactive front end runs on the wall clock and blocks for real;
// the script front end runs on a virtual clock and jumps.
class Frontend {
public:
  virtual ~Frontend() = default;
  virtual uint64_t now() = 0;
  // Advance time to `until`, or stop early at the next input edge and
  // return it. Edges are returned in time order and never lie in the future.
  virtual bool wait(uint64_t until, Edge& e) = 0;
  // Non-blocking: let a little time pass and return a due edge, if any.
  virtual bool poll(Edge& e) = 0;
  virtual void present(const uint8_t* ink, bool full) = 0;
  // Device state changes, for the window title / logs.
  virtual void onState(const char* /*state*/) {}
  // True once the user closed the window: the runner lets the device fall
  // asleep (time runs fast) so it can be resumed on the next start.
  virtual bool closing() { return false; }
  // Set the rtc clock, when resuming a device that slept between runs.
  virtual void setClock(uint64_t /*us*/) {}
};

// Thrown by front ends to end the session (window closed, script done).
struct Quit {};

struct Options {
  std::string fsRoot, nvsRoot;
  uint32_t batteryMv = 1990;         // ≈ 3.98 V after the divider, ~70 %
  uint32_t seed = 1;
  uint32_t fullRefreshMs = 0;        // time update() blocks, full / fast
  uint32_t fastRefreshMs = 0;
  bool quiet = false;
  int httpPort = 8080;
  bool httpPublic = false;
};

struct Stats {
  uint32_t fullRefreshes = 0;
  uint32_t fastRefreshes = 0;
  uint32_t boots = 0;
};

void configure(const Options& o, Frontend* fe);
Frontend* frontend();
const Stats& stats();

// Runner hooks.
void beginBoot(Wake cause);          // resets millis() and the ISR, sets cause
void detachFirmware();               // before unloading the module
void applyEdge(const Edge& e);       // outside the firmware (deep sleep)
bool buttonDown();
void requestPowerCycle();            // front end asks for a reboot
void checkPowerCycle();              // throws Restart if one was requested
const uint8_t* lastFrame();          // most recent panel contents, 1 = ink
void restorePanel(const uint8_t* ink);  // e-ink keeps its image without power

}  // namespace sim

#endif  // PALA_SIM_DEVICE_H
