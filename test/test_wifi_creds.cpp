#include "test_framework.h"
#include "map_kv_store.h"
#include "storage/wifi_creds.h"

TEST_CASE("loadWifiProfiles loads legacy single-slot credentials cleanly") {
  MapKvStore kv;
  WifiProfile out[kMaxWifiNetworks];
  CHECK_EQ(loadWifiProfiles(kv, out), 0);

  kv.putString("wifi_ssid", "HomeNet");
  kv.putString("wifi_pass", "secret");
  CHECK_EQ(loadWifiProfiles(kv, out), 1);
  CHECK_EQ(out[0].ssid, String("HomeNet"));
  CHECK_EQ(out[0].pass, String("secret"));
}

TEST_CASE("upsertWifiProfile maintains MRU order, updates passwords, and caps at 4 networks") {
  MapKvStore kv;
  CHECK(!upsertWifiProfile(kv, "   ", "pass"));

  CHECK(upsertWifiProfile(kv, "Net1", "p1"));
  CHECK(upsertWifiProfile(kv, "Net2", "p2"));
  CHECK(upsertWifiProfile(kv, "Net3", ""));
  CHECK(upsertWifiProfile(kv, "Net4", "p4"));
  CHECK(upsertWifiProfile(kv, "Net5", "p5")); // evicts Net1

  WifiProfile out[kMaxWifiNetworks];
  int n = loadWifiProfiles(kv, out);
  REQUIRE(n == 4);
  CHECK_EQ(out[0].ssid, String("Net5"));
  CHECK_EQ(out[1].ssid, String("Net4"));
  CHECK_EQ(out[2].ssid, String("Net3"));
  CHECK_EQ(out[2].pass, String(""));
  CHECK_EQ(out[3].ssid, String("Net2"));

  // Updating an existing network promotes it to slot 0 without duplicating.
  CHECK(upsertWifiProfile(kv, "Net3", "newpass"));
  n = loadWifiProfiles(kv, out);
  REQUIRE(n == 4);
  CHECK_EQ(out[0].ssid, String("Net3"));
  CHECK_EQ(out[0].pass, String("newpass"));
  CHECK_EQ(out[1].ssid, String("Net5"));
  CHECK_EQ(out[2].ssid, String("Net4"));
  CHECK_EQ(out[3].ssid, String("Net2"));
}

TEST_CASE("promoteWifiProfile skips no-op on slot 0 and promotes lower slots") {
  MapKvStore kv;
  upsertWifiProfile(kv, "Alpha", "1");
  upsertWifiProfile(kv, "Beta", "2");

  const size_t before = kv.entryCount();
  CHECK(!promoteWifiProfile(kv, "Beta")); // already slot 0
  CHECK(!promoteWifiProfile(kv, "Missing"));
  CHECK_EQ(kv.entryCount(), before);

  CHECK(promoteWifiProfile(kv, "Alpha"));
  WifiProfile out[kMaxWifiNetworks];
  REQUIRE(loadWifiProfiles(kv, out) == 2);
  CHECK_EQ(out[0].ssid, String("Alpha"));
  CHECK_EQ(out[0].pass, String("1"));
  CHECK_EQ(out[1].ssid, String("Beta"));
  CHECK_EQ(out[1].pass, String("2"));
}

TEST_CASE("removeWifiProfile compacts slots and clearWifiProfiles wipes all slots") {
  MapKvStore kv;
  upsertWifiProfile(kv, "Alpha", "1");
  upsertWifiProfile(kv, "Beta", "2");
  upsertWifiProfile(kv, "Gamma", "3");

  CHECK(!removeWifiProfile(kv, "Unknown"));
  CHECK(removeWifiProfile(kv, "Beta"));
  CHECK(!kv.has("wifi_ssid2"));
  CHECK(!kv.has("wifi_pass2"));

  WifiProfile out[kMaxWifiNetworks];
  REQUIRE(loadWifiProfiles(kv, out) == 2);
  CHECK_EQ(out[0].ssid, String("Gamma"));
  CHECK_EQ(out[1].ssid, String("Alpha"));

  clearWifiProfiles(kv);
  CHECK_EQ(loadWifiProfiles(kv, out), 0);
  CHECK(!kv.has("wifi_ssid"));
  CHECK(!kv.has("wifi_pass"));
}
