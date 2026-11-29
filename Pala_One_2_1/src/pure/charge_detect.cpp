#include "src/pure/charge_detect.h"

bool ChargeDetector::update(uint32_t mv)
{
  if (mv < kMinPlausibleMv || mv > kMaxPlausibleMv)
    return charging();

  if (mv >= kHighVoltageMv)
  {
    state_ = State::HighVoltage;
    if (mv > peakMv_)
      peakMv_ = mv;
  }
  else if (initialized_)
  {
    switch (state_)
    {
    case State::HighVoltage:
      if (mv < kReleaseMv)
      {
        state_ = State::Discharging;
        peakMv_ = 0;
      }
      break;
    case State::PlugJump:
      if (mv > peakMv_)
        peakMv_ = mv;
      if (mv + kUnplugDropMv <= prevMv_ || mv + kUnplugFromPeakMv <= peakMv_)
      {
        state_ = State::Discharging;
        peakMv_ = 0;
      }
      break;
    case State::Discharging:
      if (mv >= prevMv_ + kPlugJumpMv)
      {
        state_ = State::PlugJump;
        peakMv_ = mv;
      }
      break;
    }
  }

  prevMv_ = mv;
  initialized_ = true;
  return charging();
}
