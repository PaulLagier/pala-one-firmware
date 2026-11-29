#include "test_framework.h"
#include "pure/wifi_status_util.h"

TEST_CASE("wifiRssiToBars maps unknown and RSSI thresholds to signal bars") {
  CHECK_EQ(wifiRssiToBars(-40, false), -1);
  CHECK_EQ(wifiRssiToBars(0, false), -1);

  CHECK_EQ(wifiRssiToBars(-40, true), 4);
  CHECK_EQ(wifiRssiToBars(-55, true), 4);
  CHECK_EQ(wifiRssiToBars(-56, true), 3);
  CHECK_EQ(wifiRssiToBars(-67, true), 3);
  CHECK_EQ(wifiRssiToBars(-68, true), 2);
  CHECK_EQ(wifiRssiToBars(-78, true), 2);
  CHECK_EQ(wifiRssiToBars(-79, true), 1);
  CHECK_EQ(wifiRssiToBars(-88, true), 1);
  CHECK_EQ(wifiRssiToBars(-89, true), 0);
  CHECK_EQ(wifiRssiToBars(-100, true), 0);
}

TEST_CASE("wifiConnectProgressPct progresses cleanly across scan, candidates, hotspot, and terminal states") {
  CHECK_EQ(wifiConnectProgressPct(WifiStaStage::Idle, 0, 0, 0, false), 0);
  CHECK_EQ(wifiConnectProgressPct(WifiStaStage::Scanning, 3, 0, 0, false), 20);
  CHECK_EQ(wifiConnectProgressPct(WifiStaStage::Associating, 1, 0, 1, false), 55);
  CHECK_EQ(wifiConnectProgressPct(WifiStaStage::Associating, 3, 0, 1, false), 65);

  int prev = 20;
  for (int i = 0; i < 4; ++i) {
    const int pct = wifiConnectProgressPct(WifiStaStage::Associating, 4, i, 4, false);
    CHECK(pct > prev);
    CHECK(pct < 90);
    prev = pct;
  }

  CHECK_EQ(wifiConnectProgressPct(WifiStaStage::Failed, 2, 1, 2, true), 90);
  CHECK_EQ(wifiConnectProgressPct(WifiStaStage::Connected, 2, 0, 2, false), 100);
  CHECK_EQ(wifiConnectProgressPct(WifiStaStage::Failed, 2, 1, 2, false), 100);
}
