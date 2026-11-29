#ifndef PALA_PURE_CHARGE_DETECT_H
#define PALA_PURE_CHARGE_DETECT_H

#include "src/pure/arduino_compat.h"  // uint32_t

// ============================================================================
//  Charging detection from battery voltage alone.
//
//  The board has no VBUS/charger-status pin, so "charging" has to be inferred
//  from the battery ADC. A single threshold doesn't work: a freshly charged,
//  unplugged LiPo rests at ~4.15-4.20 V, which is indistinguishable from a
//  charger holding a partly charged cell up. Two signals are combined:
//
//    HighVoltage — the reading is above anything a resting cell can reach
//                  (> 4.20 V), so a charger must be driving it. Released with
//                  hysteresis below kReleaseMv.
//    PlugJump    — the reading rose sharply between two samples; batteries
//                  don't do that on their own, but plugging in USB does.
//                  Released when the reading drops sharply again (unplug).
//
//  The first sample after construction (boot / deep-sleep wake) has no
//  previous reading, so only HighVoltage can fire on it.
// ============================================================================

class ChargeDetector {
public:
  static constexpr uint32_t kHighVoltageMv = 4230;
  static constexpr uint32_t kReleaseMv = 4205;
  static constexpr uint32_t kPlugJumpMv = 40;
  static constexpr uint32_t kUnplugDropMv = 35;
  // A slower unplug can spread its drop over several samples; measuring it
  // against the highest reading seen while charging still catches it.
  static constexpr uint32_t kUnplugFromPeakMv = kUnplugDropMv + 10;
  static constexpr uint32_t kMinPlausibleMv = 2800;
  static constexpr uint32_t kMaxPlausibleMv = 4600;

  // Feeds one battery reading (already scaled by the board's 2:1 divider)
  // and returns whether the battery is currently considered charging.
  // Implausible readings are ignored and leave the state unchanged.
  bool update(uint32_t mv);

  bool charging() const { return state_ != State::Discharging; }

private:
  enum class State { Discharging, HighVoltage, PlugJump };

  State state_ = State::Discharging;
  uint32_t prevMv_ = 0;
  uint32_t peakMv_ = 0;
  bool initialized_ = false;
};

#endif  // PALA_PURE_CHARGE_DETECT_H
