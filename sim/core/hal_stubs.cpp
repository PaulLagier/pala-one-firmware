// Replacements for the hal/ modules that need a radio or executable heap.
// Their headers are the firmware's own; only the behaviour is faked.
#include "sim_platform.h"
#include "src/hal/app_loader.h"
#include "src/hal/ota.h"
#include "src/hal/wifi.h"
#include "src/hal/wifi_provisioning.h"

// Wi-Fi: there is no radio. Station mode never connects, so the upload
// screen always takes its hotspot path; the "hotspot" is the host, and the
// address it shows is where the fake WebServer listens (--http-port).
static bool s_active = false;
bool wifiStaBegin() { return false; }
WifiStaResult wifiStaPoll(WifiSession&) { return WifiStaResult::Failed; }
void wifiStaAbort() { s_active = false; }
WifiSession wifiBeginAccessPoint() {
  WifiSession s;
  s.mode = WifiMode::AccessPoint;
  s.primaryUrl = String("http://localhost:") + String(sim::httpPort());
  s.apSsid = "PALA-SIM";
  s.apPass = "(none)";
  s_active = true;
  return s;
}
void wifiEnd() { s_active = false; }
bool wifiActive() { return s_active; }

namespace WifiProvisioning {
void beginLocalSetup() {}
void loopLocalSetup() {}
void begin() {}
void loop() {}
bool isActive() { return false; }
void notifyUploadSession(bool) {}
}  // namespace WifiProvisioning

bool OTA::isUpdateServerReachable() { return false; }
OtaCheckResult OTA::checkAvailable(const String&) { return OtaCheckResult(); }
OtaDownloadResult OTA::download(const String&, OtaProgressFn) { return OtaDownloadResult(); }

// Apps are ESP32-S3 machine code; they cannot run on the host.
LoadResult loadAndRunApp(const char*, const PalaAPI*, uint32_t*) { return LoadResult::BadMagic; }
