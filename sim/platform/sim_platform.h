// The simulated device: clock, button GPIO, e-ink panel, sleep.
//
// Lives in the host executable and outlives firmware reloads. The fake
// system headers in sim/shim/ call into it; the firmware never includes
// this header directly.
#ifndef PALA_SIM_PLATFORM_H
#define PALA_SIM_PLATFORM_H

#include <cstdint>
#include <string>

#define SIM_API __attribute__((visibility("default")))

namespace sim {

// ---------------------------------------------------------------------------
//  Clock
//
//  `rtcUs` runs across deep sleeps (esp_rtc_get_time_us). `bootUs` is the
//  rtc time of the last boot, so millis()/esp_timer restart from 0 on wake
//  like on the device.
// ---------------------------------------------------------------------------
SIM_API uint64_t rtcUs();
SIM_API uint64_t sinceBootUs();

// Block (in simulated time) for `us`, like delay(). Input edges that happen
// meanwhile raise the button ISR at their own timestamp.
SIM_API void sleepFor(uint64_t us);

// Light sleep with an optional ext0 (button LOW) wake. Returns true if the
// button woke it, false if the timer did.
SIM_API bool lightSleep(uint64_t us, bool wakeOnLow);

// Cheap hook for busy loops that poll millis(): keeps simulated time and
// input moving without the firmware calling delay().
SIM_API void tick();

// ---------------------------------------------------------------------------
//  GPIO / interrupts
// ---------------------------------------------------------------------------
SIM_API int  digitalRead(uint8_t pin);
SIM_API void attachInterrupt(uint8_t pin, void (*isr)(), int mode);
SIM_API void interruptsEnabled(bool on);

// ---------------------------------------------------------------------------
//  Panel
//
//  250x122 1-bit buffer in the orientation the firmware draws in after
//  display.landscape(), 1 = black ink.
// ---------------------------------------------------------------------------
constexpr int kPanelW = 250;
constexpr int kPanelH = 122;

SIM_API void panelPresent(const uint8_t* ink, bool fullRefresh);

// ---------------------------------------------------------------------------
//  Wake cause, as esp_sleep_get_wakeup_cause() reports it.
// ---------------------------------------------------------------------------
enum class Wake { PowerOn, Ext0, Timer };
SIM_API Wake wakeCause();
SIM_API void setWakeCause(Wake w);

// Thrown by esp_deep_sleep_start() / esp_restart(). The runner catches them,
// reloads the firmware and runs setup() again.
struct SIM_API DeepSleep { virtual ~DeepSleep(); };
struct SIM_API Restart { virtual ~Restart(); };

// ---------------------------------------------------------------------------
//  Storage roots
// ---------------------------------------------------------------------------
SIM_API const std::string& fsRoot();   // LittleFS lives here
SIM_API const std::string& nvsRoot();  // Preferences namespaces live here

SIM_API uint32_t batteryMilliVolts();

// The fake WebServer listens here while the upload screen is open.
// httpPublic(): on all interfaces (a phone on the LAN can reach it), else
// only on localhost.
SIM_API int httpPort();
SIM_API bool httpPublic();
SIM_API uint32_t randomSeed();

// Serial output goes to stderr unless --quiet.
SIM_API void log(const char* s, size_t n);

}  // namespace sim

#endif  // PALA_SIM_PLATFORM_H
