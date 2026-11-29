#include "src/storage/wifi_creds.h"

#ifdef ARDUINO
#include "src/state.h" // prefs
#include "src/storage/preferences_store.h"
#endif

namespace {

constexpr const char *kSsidKeys[kMaxWifiNetworks] = {
    "wifi_ssid",
    "wifi_ssid1",
    "wifi_ssid2",
    "wifi_ssid3",
};

constexpr const char *kPassKeys[kMaxWifiNetworks] = {
    "wifi_pass",
    "wifi_pass1",
    "wifi_pass2",
    "wifi_pass3",
};

void writeProfiles(KeyValueStore &kv, const WifiProfile *profiles, int count) {
  if (count < 0)
    count = 0;
  if (count > kMaxWifiNetworks)
    count = kMaxWifiNetworks;

  for (int i = 0; i < count; ++i) {
    kv.putString(kSsidKeys[i], profiles[i].ssid);
    if (profiles[i].pass.length() > 0) {
      kv.putString(kPassKeys[i], profiles[i].pass);
    } else if (kv.has(kPassKeys[i])) {
      kv.remove(kPassKeys[i]);
    }
  }
  for (int i = count; i < kMaxWifiNetworks; ++i) {
    if (kv.has(kSsidKeys[i]))
      kv.remove(kSsidKeys[i]);
    if (kv.has(kPassKeys[i]))
      kv.remove(kPassKeys[i]);
  }
}

} // namespace

int loadWifiProfiles(KeyValueStore &kv, WifiProfile out[kMaxWifiNetworks]) {
  int n = 0;
  for (int i = 0; i < kMaxWifiNetworks; ++i) {
    if (!kv.has(kSsidKeys[i]))
      continue;
    String s = kv.getString(kSsidKeys[i], String());
    s.trim();
    if (s.length() == 0)
      continue;

    bool duplicate = false;
    for (int j = 0; j < n; ++j) {
      if (out[j].ssid == s) {
        duplicate = true;
        break;
      }
    }
    if (duplicate)
      continue;

    out[n].ssid = s;
    out[n].pass = kv.has(kPassKeys[i]) ? kv.getString(kPassKeys[i], String()) : String();
    ++n;
  }
  return n;
}

bool upsertWifiProfile(KeyValueStore &kv, const String &ssid, const String &pass) {
  String cleanSsid = ssid;
  cleanSsid.trim();
  if (cleanSsid.length() == 0)
    return false;

  WifiProfile existing[kMaxWifiNetworks];
  const int n = loadWifiProfiles(kv, existing);

  WifiProfile next[kMaxWifiNetworks];
  next[0] = {cleanSsid, pass};
  int nextCount = 1;
  for (int i = 0; i < n && nextCount < kMaxWifiNetworks; ++i) {
    if (existing[i].ssid == cleanSsid)
      continue;
    next[nextCount++] = existing[i];
  }

  writeProfiles(kv, next, nextCount);
  return true;
}

bool removeWifiProfile(KeyValueStore &kv, const String &ssid) {
  String cleanSsid = ssid;
  cleanSsid.trim();
  if (cleanSsid.length() == 0)
    return false;

  WifiProfile existing[kMaxWifiNetworks];
  const int n = loadWifiProfiles(kv, existing);
  WifiProfile next[kMaxWifiNetworks];
  int nextCount = 0;
  bool removed = false;

  for (int i = 0; i < n; ++i) {
    if (existing[i].ssid == cleanSsid) {
      removed = true;
      continue;
    }
    next[nextCount++] = existing[i];
  }
  if (!removed)
    return false;

  writeProfiles(kv, next, nextCount);
  return true;
}

bool promoteWifiProfile(KeyValueStore &kv, const String &ssid) {
  String cleanSsid = ssid;
  cleanSsid.trim();
  if (cleanSsid.length() == 0)
    return false;

  WifiProfile existing[kMaxWifiNetworks];
  const int n = loadWifiProfiles(kv, existing);
  if (n <= 1 || existing[0].ssid == cleanSsid)
    return false;

  int found = -1;
  for (int i = 1; i < n; ++i) {
    if (existing[i].ssid == cleanSsid) {
      found = i;
      break;
    }
  }
  if (found < 0)
    return false;

  WifiProfile next[kMaxWifiNetworks];
  next[0] = existing[found];
  int nextCount = 1;
  for (int i = 0; i < n; ++i) {
    if (i == found)
      continue;
    next[nextCount++] = existing[i];
  }

  writeProfiles(kv, next, nextCount);
  return true;
}

void clearWifiProfiles(KeyValueStore &kv) {
  writeProfiles(kv, nullptr, 0);
}

#ifdef ARDUINO
namespace WifiCreds {

bool has() { return count() > 0; }

int count() {
  WifiProfile profiles[kMaxWifiNetworks];
  return loadAll(profiles);
}

int loadAll(WifiProfile out[kMaxWifiNetworks]) {
  PreferencesStore kv(prefs);
  return loadWifiProfiles(kv, out);
}

String ssid() {
  WifiProfile profiles[kMaxWifiNetworks];
  if (loadAll(profiles) == 0)
    return String();
  return profiles[0].ssid;
}

String pass() {
  WifiProfile profiles[kMaxWifiNetworks];
  if (loadAll(profiles) == 0)
    return String();
  return profiles[0].pass;
}

bool findPass(const String &ssid, String &outPass) {
  String target = ssid;
  target.trim();
  if (target.length() == 0)
    return false;
  WifiProfile profiles[kMaxWifiNetworks];
  const int n = loadAll(profiles);
  for (int i = 0; i < n; ++i) {
    if (profiles[i].ssid == target) {
      outPass = profiles[i].pass;
      return true;
    }
  }
  return false;
}

void save(const String &ssid, const String &pass) {
  PreferencesStore kv(prefs);
  upsertWifiProfile(kv, ssid, pass);
}

bool remove(const String &ssid) {
  PreferencesStore kv(prefs);
  return removeWifiProfile(kv, ssid);
}

void promote(const String &ssid) {
  PreferencesStore kv(prefs);
  promoteWifiProfile(kv, ssid);
}

// cppcheck-suppress unusedFunction
void clear() {
  PreferencesStore kv(prefs);
  clearWifiProfiles(kv);
}

} // namespace WifiCreds
#endif // ARDUINO
