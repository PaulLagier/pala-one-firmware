// Arduino / ESP-IDF entry points that the fake headers declare. Compiled into
// the firmware module, so their globals are re-created on every simulated
// boot, like the device's.
#include <Arduino.h>
#include <WiFi.h>
#include <esp_random.h>
#include <esp_sleep.h>
#include <esp_system.h>

#include <random>

HardwareSerial Serial;
EspClass ESP;
WiFiClass WiFi;

uint32_t analogReadMilliVolts(uint8_t) { return sim::batteryMilliVolts(); }

static std::mt19937& rng() {
  static std::mt19937 r(sim::randomSeed());
  return r;
}
uint32_t esp_random() { return (uint32_t)rng()(); }
long random(long max) { return max <= 0 ? 0 : (long)(esp_random() % (uint32_t)max); }
long random(long min, long max) { return max <= min ? min : min + random(max - min); }
void randomSeed(unsigned long seed) { rng().seed((uint32_t)seed); }

void EspClass::restart() { esp_restart(); }
void esp_restart() { throw sim::Restart(); }

// ---------------------------------------------------------------------------
//  Sleep
// ---------------------------------------------------------------------------
static uint64_t s_timerWakeUs = 0;
static bool s_ext0 = false;

esp_sleep_wakeup_cause_t esp_sleep_get_wakeup_cause() {
  switch (sim::wakeCause()) {
    case sim::Wake::Ext0: return ESP_SLEEP_WAKEUP_EXT0;
    case sim::Wake::Timer: return ESP_SLEEP_WAKEUP_TIMER;
    default: return ESP_SLEEP_WAKEUP_UNDEFINED;
  }
}
esp_err_t esp_sleep_enable_ext0_wakeup(gpio_num_t, int) { s_ext0 = true; return ESP_OK; }
esp_err_t esp_sleep_enable_timer_wakeup(uint64_t us) { s_timerWakeUs = us; return ESP_OK; }
esp_err_t esp_sleep_disable_wakeup_source(esp_sleep_source_t src) {
  if (src == ESP_SLEEP_WAKEUP_ALL || src == ESP_SLEEP_WAKEUP_EXT0) s_ext0 = false;
  if (src == ESP_SLEEP_WAKEUP_ALL || src == ESP_SLEEP_WAKEUP_TIMER) s_timerWakeUs = 0;
  return ESP_OK;
}
esp_err_t esp_light_sleep_start() {
  uint64_t us = s_timerWakeUs ? s_timerWakeUs : UINT64_MAX / 4;
  bool woke = sim::lightSleep(us, s_ext0);
  sim::setWakeCause(woke ? sim::Wake::Ext0 : sim::Wake::Timer);
  return ESP_OK;
}
void esp_deep_sleep_start() { throw sim::DeepSleep(); }

#if !defined(__APPLE__)
// The runner finds RTC memory through this (on macOS it reads the Mach-O
// section directly). The linker defines the bounds for the "rtc_data" section.
extern "C" {
extern uint8_t __start_rtc_data[] __attribute__((weak));
extern uint8_t __stop_rtc_data[] __attribute__((weak));
__attribute__((visibility("default"))) uint8_t* sim_rtc_section(size_t* n) {
  *n = __start_rtc_data ? (size_t)(__stop_rtc_data - __start_rtc_data) : 0;
  return __start_rtc_data;
}
}
#endif
uint64_t esp_rtc_get_time_us() { return sim::rtcUs(); }
