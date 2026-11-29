#ifndef PALA_STORAGE_WIFI_CREDS_H
#define PALA_STORAGE_WIFI_CREDS_H

#include "src/storage/kv_store.h"

struct WifiProfile {
  String ssid;
  String pass;
};

static constexpr int kMaxWifiNetworks = 4;

// ============================================================================
//  Testable KV-store-backed API (host-compatible)
//
//  Persists up to `kMaxWifiNetworks` profiles in Most-Recently-Used order
//  inside the shared NVS namespace. Slot 0 keeps the historical `"wifi_ssid"` /
//  `"wifi_pass"` keys so existing single-network devices upgrade seamlessly.
// ============================================================================
int loadWifiProfiles(KeyValueStore &kv, WifiProfile out[kMaxWifiNetworks]);
bool upsertWifiProfile(KeyValueStore &kv, const String &ssid, const String &pass);
bool removeWifiProfile(KeyValueStore &kv, const String &ssid);
bool promoteWifiProfile(KeyValueStore &kv, const String &ssid);
void clearWifiProfiles(KeyValueStore &kv);

#ifdef ARDUINO
namespace WifiCreds {

bool has();                                   // true iff >= 1 network is saved
int count();                                  // number of saved networks [0..kMaxWifiNetworks]
int loadAll(WifiProfile out[kMaxWifiNetworks]);
String ssid();                                // slot 0 SSID ("" if not set)
String pass();                                // slot 0 password ("" if not set)
bool findPass(const String &ssid, String &outPass);
void save(const String &ssid, const String &pass);
bool remove(const String &ssid);
void promote(const String &ssid);
void clear();

} // namespace WifiCreds
#endif // ARDUINO

#endif // PALA_STORAGE_WIFI_CREDS_H
