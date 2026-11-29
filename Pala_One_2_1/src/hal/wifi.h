#ifndef PALA_HAL_WIFI_H
#define PALA_HAL_WIFI_H

#include <Arduino.h>
#include "src/pure/wifi_status_util.h"

// Upload-session network primitives. All non-blocking — the upload and update
// screens drive the session UI using wifiStaPoll() and wifiStaStatus() so the
// main loop stays alive throughout (button events, Improv polling, screen
// redraws keep working through scan and slow STA association).
//
// Typical sequence:
//
//   if (wifiStaBegin()) {
//     // poll wifiStaPoll() each loop iteration; wifiStaStatus() reports live
//     // scan/candidate progress via a monotonic `revision`. On Connected, take
//     // the session. Per-phase timeouts are handled internally; on Failed,
//     // call wifiStaAbort() and fall back to wifiBeginAccessPoint() or show error.
//   } else {
//     // no stored creds — straight to AP.
//     session = wifiBeginAccessPoint();
//   }
//   ... use session ...
//   wifiEnd();
//
// CPU clock: any of the begin functions bumps to 240 MHz (Wi-Fi needs it);
// wifiEnd() drops back to 80 MHz. wifiStaAbort() leaves the clock alone in
// case the caller is about to call wifiBeginAccessPoint().

enum class WifiMode { Station, AccessPoint };

struct WifiSession {
  WifiMode    mode = WifiMode::AccessPoint;
  String      primaryUrl;     // STA: http://pala-one.local  AP: http://192.168.4.1
  String      fallbackUrl;    // STA: http://<lan-ip>        AP: ""
  const char* apSsid = "";    // populated in AccessPoint mode only
  const char* apPass = "";    // populated in AccessPoint mode only
  String      staSsid;        // populated in Station mode only
  int32_t     staRssi = 0;    // populated in Station mode only
  bool        staRssiKnown = false;
};

struct WifiStaStatus {
  WifiStaStage   stage            = WifiStaStage::Idle;
  uint32_t       revision         = 0;
  int            profileCount     = 0;
  int            scanMatched      = 0;
  bool           scanDone         = false;
  bool           hiddenFallback   = false;
  int            candIdx          = 0;
  int            candCount        = 0;
  String         currentSsid;
  int32_t        currentRssi      = -999;
  bool           currentRssiKnown = false;
  String         lastFailedSsid;
  WifiFailReason lastFailReason   = WifiFailReason::None;
  WifiFailReason failReason       = WifiFailReason::None;
};

enum class WifiStaResult {
  Connecting,   // still scanning or associating — keep polling
  Connected,    // associated; `out` is filled, stop polling
  Failed,       // all candidates failed or timed out
};

// Kick off an STA association attempt against the stored credentials.
// Returns false if no creds are saved (caller should go straight to AP).
// Non-blocking; bumps CPU to 240 MHz.
bool          wifiStaBegin();

// Poll the in-flight STA attempt. On Connected, `out` is filled with the
// session and the caller takes ownership. Per-phase timeouts (scan and each
// candidate attempt) are handled internally; on Failed, all candidates have been
// tried and the caller should abort/end or show failure details from
// wifiStaStatus().
WifiStaResult wifiStaPoll(WifiSession& out);

// Live snapshot of the current or most recent STA connection attempt.
const WifiStaStatus& wifiStaStatus();

// Tear down an in-flight STA attempt. Cheaper than wifiEnd() because no
// full session was ever brought up; leaves the CPU clock alone since the
// caller typically calls wifiBeginAccessPoint() next.
void          wifiStaAbort();

// Bring up SoftAP. Always succeeds. Bumps CPU to 240 MHz if not already.
WifiSession   wifiBeginAccessPoint();

// Tears down whichever mode is active and drops CPU back to 80 MHz.
void          wifiEnd();

// True while the radio has been brought up by one of the begin functions
// above and not yet torn down. This is a UI-facing indicator for the header
// status tray, not a link-state query — in Station mode it goes true at
// wifiStaBegin(), i.e. while still associating, not at WL_CONNECTED.
//
// Caveat: Sleep::enter() releases the radio directly rather than through
// wifiEnd(), so the flag stays true across that call. Harmless, because deep
// sleep is a reboot and statics re-initialize on wake.
bool          wifiActive();

#endif  // PALA_HAL_WIFI_H
