#include "src/hal/wifi.h"

#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_bt.h>
#include <esp_wifi.h>

#include "src/state.h" // AP_SSID, AP_PASS
#include "src/storage/wifi_creds.h"

static constexpr const char *kMdnsHost = "pala-one";
static constexpr uint32_t kScanTimeoutMs = 5000;
static constexpr uint32_t kCandidateMinSettleMs = 400;
static constexpr uint32_t kHiddenFallbackTimeoutMs = 3500;
static constexpr uint32_t kMultiCandidateTimeoutMs = 5000;
static constexpr uint32_t kSingleCandidateTimeoutMs = 9000;

namespace {

enum class StaPhase { Idle, Scanning, Associating };

struct RankedCandidate {
  int profileIdx = 0;
  int32_t rssi = -999;
};

StaPhase s_phase = StaPhase::Idle;
WifiProfile s_profiles[kMaxWifiNetworks];
int s_profileCount = 0;
WifiProfile s_candidates[kMaxWifiNetworks];
int32_t s_candRssi[kMaxWifiNetworks] = {};
bool s_candRssiKnown[kMaxWifiNetworks] = {};
int s_candCount = 0;
int s_candIdx = 0;
uint32_t s_attemptStartMs = 0;
uint32_t s_scanStartMs = 0;
WifiStaStatus s_status;

// Cached STA SSID so wifiStaPoll() can fill the WifiSession without going
// back to NVS. Cleared by wifiStaAbort() / wifiEnd().
String s_staSsid;

// True between any successful begin and the matching teardown. Drives the
// header status icon policy; cleared on abort or end.
bool s_wifiActive = false;

WifiFailReason statusToFailReason(wl_status_t st, bool timedOut, bool hiddenFallback) {
  switch (st) {
  case WL_NO_SSID_AVAIL:
    return WifiFailReason::NotFound;
  case WL_CONNECT_FAILED:
    return WifiFailReason::AuthFailed;
  case WL_CONNECTION_LOST:
    return WifiFailReason::ConnectionLost;
  default:
    break;
  }
  if (timedOut) {
    return hiddenFallback ? WifiFailReason::NotFound : WifiFailReason::TimedOut;
  }
  return WifiFailReason::TimedOut;
}

bool startMdns() {
  MDNS.end();
  if (!MDNS.begin(kMdnsHost)) {
    Serial.println("[wifi] MDNS.begin failed");
    return false;
  }
  MDNS.setInstanceName("Pala One");
  MDNS.addService("http", "tcp", 80);
  return true;
}

void startCandidate(int idx) {
  s_candIdx = idx;
  const WifiProfile &p = s_candidates[idx];
  s_staSsid = p.ssid;
  s_attemptStartMs = millis();
  s_phase = StaPhase::Associating;

  s_status.stage = WifiStaStage::Associating;
  s_status.candIdx = idx;
  s_status.candCount = s_candCount;
  s_status.currentSsid = p.ssid;
  s_status.currentRssi = s_candRssi[idx];
  s_status.currentRssiKnown = s_candRssiKnown[idx];
  ++s_status.revision;

  const char *pass = p.pass.length() > 0 ? p.pass.c_str() : nullptr;
  WiFi.begin(p.ssid.c_str(), pass);
}

void buildCandidatesFromScan(int scanCount) {
  RankedCandidate ranked[kMaxWifiNetworks];
  int rankedCount = 0;

  if (scanCount > 0) {
    for (int p = 0; p < s_profileCount; ++p) {
      int32_t bestRssi = -999;
      bool matched = false;
      for (int i = 0; i < scanCount; ++i) {
        if (WiFi.SSID(i) == s_profiles[p].ssid) {
          const int32_t r = WiFi.RSSI(i);
          if (!matched || r > bestRssi) {
            bestRssi = r;
            matched = true;
          }
        }
      }
      if (matched) {
        ranked[rankedCount++] = {p, bestRssi};
      }
    }
  }

  for (int i = 1; i < rankedCount; ++i) {
    const RankedCandidate key = ranked[i];
    int j = i - 1;
    while (j >= 0 && ranked[j].rssi < key.rssi) {
      ranked[j + 1] = ranked[j];
      --j;
    }
    ranked[j + 1] = key;
  }

  s_status.scanDone = (scanCount >= 0);
  s_status.scanMatched = rankedCount;
  s_status.hiddenFallback = (rankedCount == 0);

  if (rankedCount > 0) {
    s_candCount = rankedCount;
    for (int i = 0; i < rankedCount; ++i) {
      s_candidates[i] = s_profiles[ranked[i].profileIdx];
      s_candRssi[i] = ranked[i].rssi;
      s_candRssiKnown[i] = true;
    }
  } else {
    // Hidden network or failed scan — fall back to most recently used profile.
    s_candidates[0] = s_profiles[0];
    s_candRssi[0] = -999;
    s_candRssiKnown[0] = false;
    s_candCount = 1;
  }
}

void resetStaState() {
  WiFi.scanDelete();
  s_phase = StaPhase::Idle;
  s_profileCount = 0;
  s_candCount = 0;
  s_candIdx = 0;
  s_attemptStartMs = 0;
  s_scanStartMs = 0;
  s_staSsid = "";
}

} // namespace

// cppcheck-suppress unusedFunction
bool wifiActive() { return s_wifiActive; }

const WifiStaStatus &wifiStaStatus() { return s_status; }

bool wifiStaBegin() {
  s_profileCount = WifiCreds::loadAll(s_profiles);
  if (s_profileCount <= 0)
    return false;

  setCpuFrequencyMhz(240);

  // Disable modem sleep before associating so multicast mDNS queries and HTTP
  // requests aren't delayed or dropped between DTIM beacons.
  WiFi.setSleep(false);
  WiFi.setHostname(kMdnsHost);
  WiFi.mode(WIFI_STA);
  s_wifiActive = true;
  s_candCount = 0;
  s_candIdx = 0;

  const uint32_t nextRev = s_status.revision + 1;
  s_status = WifiStaStatus();
  s_status.revision = nextRev;
  s_status.profileCount = s_profileCount;

  if (s_profileCount == 1) {
    s_candidates[0] = s_profiles[0];
    s_candRssi[0] = -999;
    s_candRssiKnown[0] = false;
    s_candCount = 1;
    startCandidate(0);
    return true;
  }

  WiFi.scanDelete();
  WiFi.scanNetworks(/*async=*/true, /*show_hidden=*/false);
  s_scanStartMs = millis();
  s_phase = StaPhase::Scanning;
  s_status.stage = WifiStaStage::Scanning;
  return true;
}

WifiStaResult wifiStaPoll(WifiSession &out) {
  if (s_phase == StaPhase::Scanning) {
    const int n = WiFi.scanComplete();
    const bool scanTimedOut =
        (n == WIFI_SCAN_RUNNING) &&
        (static_cast<uint32_t>(millis() - s_scanStartMs) >= kScanTimeoutMs);
    if (n == WIFI_SCAN_RUNNING && !scanTimedOut) {
      return WifiStaResult::Connecting;
    }
    buildCandidatesFromScan(scanTimedOut ? -1 : n);
    WiFi.scanDelete();
    startCandidate(0);
    return WifiStaResult::Connecting;
  }

  if (s_phase != StaPhase::Associating) {
    return WifiStaResult::Failed;
  }

  const wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED) {
    IPAddress ip = WiFi.localIP();
    esp_wifi_set_ps(WIFI_PS_NONE);
    const bool mdnsOk = startMdns();
    WifiCreds::promote(s_staSsid);

    out.mode = WifiMode::Station;
    out.staSsid = s_staSsid;
    out.staRssi = WiFi.RSSI();
    out.staRssiKnown = true;
    if (mdnsOk) {
      out.primaryUrl = String("http://") + kMdnsHost + ".local";
      out.fallbackUrl = String("http://") + ip.toString();
    } else {
      out.primaryUrl = String("http://") + ip.toString();
      out.fallbackUrl = "";
    }
    s_status.stage = WifiStaStage::Connected;
    s_status.currentRssi = out.staRssi;
    s_status.currentRssiKnown = true;
    ++s_status.revision;
    s_phase = StaPhase::Idle;
    return WifiStaResult::Connected;
  }

  const uint32_t elapsed = static_cast<uint32_t>(millis() - s_attemptStartMs);
  const uint32_t candLimitMs = s_status.hiddenFallback
                                   ? kHiddenFallbackTimeoutMs
                                   : (s_candCount > 1 ? kMultiCandidateTimeoutMs
                                                      : kSingleCandidateTimeoutMs);
  const bool hardFailure = (elapsed >= kCandidateMinSettleMs) &&
                           (st == WL_NO_SSID_AVAIL || st == WL_CONNECT_FAILED ||
                            st == WL_CONNECTION_LOST);
  const bool candTimedOut = (elapsed >= candLimitMs);

  if (hardFailure || candTimedOut) {
    const WifiFailReason reason =
        statusToFailReason(st, candTimedOut, s_status.hiddenFallback);
    s_status.lastFailedSsid = s_staSsid;
    s_status.lastFailReason = reason;
    if (s_candIdx + 1 < s_candCount) {
      WiFi.disconnect(false, false);
      startCandidate(s_candIdx + 1);
      return WifiStaResult::Connecting;
    }
    s_status.stage = WifiStaStage::Failed;
    s_status.failReason = reason;
    ++s_status.revision;
    s_phase = StaPhase::Idle;
    return WifiStaResult::Failed;
  }

  return WifiStaResult::Connecting;
}

void wifiStaAbort() {
  MDNS.end();
  WiFi.disconnect(true, true);
  WiFi.mode(WIFI_OFF);
  resetStaState();
  // Cleared here too: a caller that aborts without falling through to
  // wifiBeginAccessPoint() would otherwise leave the flag stuck on. The
  // normal fallback path re-sets it a moment later.
  s_wifiActive = false;
  // CPU clock stays at 240 MHz — the typical next call is
  // wifiBeginAccessPoint() which needs it anyway. wifiEnd() drops it.
}

WifiSession wifiBeginAccessPoint() {
  setCpuFrequencyMhz(240);

  WiFi.setSleep(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAPsetHostname(kMdnsHost);
  WiFi.softAP(AP_SSID, AP_PASS);
  startMdns();
  s_wifiActive = true;
  IPAddress ip = WiFi.softAPIP();

  WifiSession s;
  s.mode = WifiMode::AccessPoint;
  s.apSsid = AP_SSID;
  s.apPass = AP_PASS;
  s.primaryUrl = String("http://") + ip.toString();
  return s;
}

void wifiEnd() {
  MDNS.end();
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true, true);
  WiFi.mode(WIFI_OFF);
  delay(100);
  btStop();
  resetStaState();
  s_wifiActive = false;
  setCpuFrequencyMhz(80);
}
