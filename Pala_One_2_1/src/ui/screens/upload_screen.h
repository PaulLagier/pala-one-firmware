#ifndef PALA_UI_SCREENS_UPLOAD_SCREEN_H
#define PALA_UI_SCREENS_UPLOAD_SCREEN_H

#include "src/hal/wifi.h" // WifiSession (cached for draw())
#include "src/ui/screen.h"

class UploadScreen : public Screen {
public:
  void onEnter() override;
  void onButton(const ButtonEvent &e) override;
  void draw() override;
  void onIdleTick() override;

  // The Wi-Fi session (AP or STA) can't keep running while the device
  // deep-sleeps.
  // Block sleep while the Wi-Fi session is active.
  bool allowSleep() const override { return false; }

  // Resets the auto-exit inactivity timer while the HTTP server is live.
  void touchActivity();

private:
  // Three phases:
  //   ConnectingSta — STA association in flight; onIdleTick polls and updates
  //                   on status revisions, non-system buttons fall back to AP.
  //   StartingAp    — brief transition while SoftAP starts.
  //   Ready         — session is live (STA or AP); onIdleTick services the
  //                   HTTP server, ACTION_HOME exits to the library.
  enum class Phase { ConnectingSta, StartingAp, Ready };

  Phase phase_ = Phase::Ready;
  uint32_t startedMs_ = 0;     // for the auto-exit timer (set on entry to Ready)
  WifiStaStatus staStatus_;    // live/last STA progress for connecting & AP transition views
  uint32_t lastStaRev_ = 0;    // last drawn WifiStaStatus::revision
  WifiSession net_;            // cached session info shown by draw()

  void beginSession();
  void enterReady();                    // server.begin + draw — used after STA or AP setup
  void fallbackToAp(bool userRequested);// abort STA in flight, bring up AP, enter Ready
  void stopSessionToLibrary();
};

extern UploadScreen g_uploadScreen;

// Called by HTTP handlers to postpone auto-exit while the browser is active.
void notifyWebActivity();

#endif // PALA_UI_SCREENS_UPLOAD_SCREEN_H
