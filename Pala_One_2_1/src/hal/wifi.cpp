#include "src/hal/wifi.h"

#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_bt.h>
#include <esp_wifi.h>

#include "src/state.h"               // AP_SSID, AP_PASS
#include "src/storage/wifi_creds.h"

static constexpr const char* kMdnsHost = "pala-one";

// Restart mDNS cleanly so retries or mode changes never leave stale state.
static bool startMdns() {
  MDNS.end();
  if (!MDNS.begin(kMdnsHost)) {
    Serial.println("[wifi] MDNS.begin failed");
    return false;
  }
  MDNS.setInstanceName("Pala One");
  MDNS.addService("http", "tcp", 80);
  return true;
}

// Cached STA SSID so wifiStaPoll() can fill the WifiSession without going
// back to NVS. Cleared by wifiStaAbort() / wifiEnd().
static String s_staSsid;

// True between any successful begin and the matching teardown. Drives the
// header status icon; see wifiActive() in the header for the caveats.
static bool s_wifiActive = false;

bool wifiActive() { return s_wifiActive; }

bool wifiStaBegin() {
  if (!WifiCreds::has()) return false;

  setCpuFrequencyMhz(240);

  s_staSsid = WifiCreds::ssid();
  const String pass = WifiCreds::pass();

  // Disable modem sleep before associating so multicast mDNS queries and HTTP
  // requests aren't delayed or dropped between DTIM beacons.
  WiFi.setSleep(false);
  WiFi.setHostname(kMdnsHost);
  WiFi.mode(WIFI_STA);
  WiFi.begin(s_staSsid.c_str(), pass.c_str());
  s_wifiActive = true;
  return true;
}

WifiStaResult wifiStaPoll(WifiSession& out) {
  switch (WiFi.status()) {
    case WL_CONNECTED: {
      IPAddress ip = WiFi.localIP();
      esp_wifi_set_ps(WIFI_PS_NONE);
      const bool mdnsOk = startMdns();

      out.mode    = WifiMode::Station;
      out.staSsid = s_staSsid;
      if (mdnsOk) {
        out.primaryUrl  = String("http://") + kMdnsHost + ".local";
        out.fallbackUrl = String("http://") + ip.toString();
      } else {
        out.primaryUrl  = String("http://") + ip.toString();
        out.fallbackUrl = "";
      }
      return WifiStaResult::Connected;
    }
    case WL_NO_SSID_AVAIL:
    case WL_CONNECT_FAILED:
    case WL_CONNECTION_LOST:
      return WifiStaResult::Failed;
    default:
      return WifiStaResult::Connecting;
  }
}

void wifiStaAbort() {
  MDNS.end();
  WiFi.disconnect(true, true);
  WiFi.mode(WIFI_OFF);
  s_staSsid = "";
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
  s.mode       = WifiMode::AccessPoint;
  s.apSsid     = AP_SSID;
  s.apPass     = AP_PASS;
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
  s_staSsid = "";
  s_wifiActive = false;
  setCpuFrequencyMhz(80);  // back to low-power idle
}
