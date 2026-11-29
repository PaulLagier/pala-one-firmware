// Tests for src/pure/charge_detect.cpp.

#include "test_framework.h"
#include "pure/charge_detect.h"

TEST_CASE("ChargeDetector - fully charged unplugged battery is not charging") {
  ChargeDetector d;
  CHECK(!d.update(4180));
  CHECK(!d.update(4195));
  CHECK(!d.update(4170));
  CHECK(!d.charging());
}

TEST_CASE("ChargeDetector - first reading only trusts the high-voltage threshold") {
  ChargeDetector low;
  CHECK(!low.update(3900));

  ChargeDetector high;
  CHECK(high.update(4240));
}

TEST_CASE("ChargeDetector - normal discharge never reports charging") {
  ChargeDetector d;
  for (uint32_t mv = 4200; mv >= 3500; mv -= 10)
    CHECK(!d.update(mv));
}

TEST_CASE("ChargeDetector - small upward noise is not a plug-in") {
  ChargeDetector d;
  d.update(3800);
  CHECK(!d.update(3800 + ChargeDetector::kPlugJumpMv - 1));
}

TEST_CASE("ChargeDetector - sharp rise mid-session is a plug-in, sharp drop an unplug") {
  ChargeDetector d;
  CHECK(!d.update(3680));
  CHECK(d.update(3720));   // +40 mV
  CHECK(d.update(3740));   // charging keeps the voltage up
  CHECK(!d.update(3700));  // -40 mV
}

TEST_CASE("ChargeDetector - gradual unplug is caught against the charging peak") {
  ChargeDetector d;
  d.update(3800);
  CHECK(d.update(3850));
  CHECK(d.update(3880));   // peak
  CHECK(d.update(3860));   // -20 from prev, -20 from peak
  CHECK(d.update(3845));   // -15 from prev, -35 from peak
  CHECK(!d.update(3835));  // -45 from peak
}

TEST_CASE("ChargeDetector - high-voltage charging releases with hysteresis") {
  ChargeDetector d;
  d.update(4100);
  CHECK(d.update(4240));
  CHECK(d.update(4215));   // between release and trigger: still charging
  CHECK(d.update(ChargeDetector::kReleaseMv));
  CHECK(!d.update(ChargeDetector::kReleaseMv - 1));
}

TEST_CASE("ChargeDetector - implausible readings are ignored") {
  ChargeDetector d;
  d.update(3800);
  CHECK(!d.update(5000));
  CHECK(!d.update(100));
  // The glitches must not become the baseline for jump detection either.
  CHECK(!d.update(3810));
}
