// Arduino core (arduino-esp32 flavour) for the simulator. Timing, GPIO and
// interrupts go to the simulated device in sim/platform/.
#ifndef SIM_ARDUINO_H
#define SIM_ARDUINO_H

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "Print.h"
#include "WString.h"
#include "esp_attr.h"
#include "sim_platform.h"
#include "pgmspace.h"

typedef uint8_t byte;
typedef bool boolean;

#define HIGH 1
#define LOW 0
#define INPUT 0x01
#define OUTPUT 0x03
#define INPUT_PULLUP 0x05
#define INPUT_PULLDOWN 0x09
#define RISING 0x01
#define FALLING 0x02
#define CHANGE 0x03

using std::max;
using std::min;
template <typename T, typename U> auto min(T a, U b) -> decltype(a < b ? a : b) { return a < b ? a : b; }
template <typename T, typename U> auto max(T a, U b) -> decltype(a > b ? a : b) { return a > b ? a : b; }
#define PI 3.1415926535897932384626433832795
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105
#define radians(deg) ((deg) * DEG_TO_RAD)
#define degrees(rad) ((rad) * RAD_TO_DEG)
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }

inline unsigned long millis() { sim::tick(); return (unsigned long)(sim::sinceBootUs() / 1000ULL); }
inline unsigned long micros() { sim::tick(); return (unsigned long)sim::sinceBootUs(); }
inline void delay(uint32_t ms) { sim::sleepFor((uint64_t)ms * 1000ULL); }
inline void delayMicroseconds(uint32_t us) { sim::sleepFor(us); }
inline void yield() { sim::tick(); }

inline void pinMode(uint8_t, uint8_t) {}
inline int digitalRead(uint8_t pin) { return sim::digitalRead(pin); }
inline void digitalWrite(uint8_t, uint8_t) {}
inline int digitalPinToInterrupt(int pin) { return pin; }
inline void attachInterrupt(int pin, void (*isr)(), int mode) { sim::attachInterrupt((uint8_t)pin, isr, mode); }
inline void detachInterrupt(int pin) { sim::attachInterrupt((uint8_t)pin, nullptr, 0); }
inline void noInterrupts() { sim::interruptsEnabled(false); }
inline void interrupts() { sim::interruptsEnabled(true); }

// Battery ADC: a full-ish cell through the Wireless Paper's divider.
typedef enum { ADC_0db, ADC_2_5db, ADC_6db, ADC_11db } adc_attenuation_t;
inline void analogReadResolution(uint8_t) {}
inline void analogSetPinAttenuation(uint8_t, adc_attenuation_t) {}
uint32_t analogReadMilliVolts(uint8_t pin);
inline uint16_t analogRead(uint8_t pin) { return (uint16_t)analogReadMilliVolts(pin); }

inline bool setCpuFrequencyMhz(uint32_t) { return true; }
inline uint32_t getCpuFrequencyMhz() { return 240; }

long random(long max);
long random(long min, long max);
void randomSeed(unsigned long seed);

class HardwareSerial : public Stream {
public:
  void begin(unsigned long, ...) {}
  void end() {}
  size_t write(uint8_t c) override { sim::log((const char*)&c, 1); return 1; }
  size_t write(const uint8_t* b, size_t n) override { sim::log((const char*)b, n); return n; }
  using Print::write;
  int available() override { return 0; }
  int read() override { return -1; }
  explicit operator bool() const { return false; }  // no USB host attached
  void setTxTimeoutMs(uint32_t) {}
};
extern HardwareSerial Serial;
typedef HardwareSerial HWCDC;

class EspClass {
public:
  uint64_t getEfuseMac() { return 0x5A1A0000C0FFEEULL; }
  uint32_t getFreeHeap() { return 200 * 1024; }
  uint32_t getHeapSize() { return 320 * 1024; }
  uint32_t getMinFreeHeap() { return 150 * 1024; }
  uint32_t getMaxAllocHeap() { return 100 * 1024; }
  uint32_t getFlashChipSize() { return 8 * 1024 * 1024; }
  uint32_t getFreeSketchSpace() { return 3 * 1024 * 1024; }
  const char* getSdkVersion() { return "sim"; }
  const char* getChipModel() { return "ESP32-S3 (sim)"; }
  [[noreturn]] void restart();
};
extern EspClass ESP;

#endif
