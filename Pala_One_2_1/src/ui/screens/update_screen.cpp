#include "src/ui/screens/update_screen.h"

#include <esp_system.h>
#include "src/config.h"
#include "src/hal/display.h"
#include "src/hal/input.h"
#include "src/hal/ota.h"
#include "src/hal/wifi.h"
#include "src/hal/wifi_provisioning.h"
#include "src/state.h"
#include "src/storage/wifi_creds.h"
#include "src/ui/font.h"
#include "src/ui/lock.h"
#include "src/ui/reader_actions.h"
#include "src/ui/screen_settings.h"
#include "src/ui/screens/library_screen.h"
#include "src/ui/sleep.h"
#include "src/ui/widgets.h"
#include "src/ui/wifi_connect_view.h"
#include "src/build_info.h"

static constexpr const char* kKeyOtaChannel = "cfg_ota_channel";

// Static progress callback — called from OTA::download() during the blocking
// binary stream. Fires g_updateScreen.setProgress() which throttles redraws.
static void onDownloadProgress(int pct) {
  g_updateScreen.setProgress(pct);
}

// ----------------------------------------------------------------------------
//  NVS helpers
// ----------------------------------------------------------------------------
void UpdateScreen::loadChannel() {
  stableChan_ = (prefs.getString(kKeyOtaChannel, "stable") == "stable");
}

void UpdateScreen::saveChannel() {
  prefs.putString(kKeyOtaChannel, stableChan_ ? "stable" : "dev");
}

// ----------------------------------------------------------------------------
//  Progress update (called during blocking download)
// ----------------------------------------------------------------------------
void UpdateScreen::setProgress(int pct) {
  if (pct < 0)
    pct = 0;
  else if (pct > 100)
    pct = 100;
  progress_ = pct;
  if (pct == 100 || pct >= lastDrawnProgress_ + 5) {
    lastDrawnProgress_ = pct;
    draw();
  }
}

// ----------------------------------------------------------------------------
//  Exit
// ----------------------------------------------------------------------------
void UpdateScreen::exitToLibrary() {
  if (wifiStarted_) {
    wifiEnd();
    WifiProvisioning::notifyUploadSession(false);
    wifiStarted_ = false;
  }
  nextScreen = &g_libraryScreen;
}

// ----------------------------------------------------------------------------
//  Lifecycle
// ----------------------------------------------------------------------------
void UpdateScreen::startWifiConnect() {
  wifiStarted_ = false;
  staStatus_   = WifiStaStatus();
  lastStaRev_  = 0;

  if (!WifiCreds::has()) {
    phase_ = Phase::NoCreds;
  } else if (wifiStaBegin()) {
    wifiStarted_ = true;
    WifiProvisioning::notifyUploadSession(true);
    phase_       = Phase::Connecting;
    staStatus_   = wifiStaStatus();
    lastStaRev_  = staStatus_.revision;
  } else {
    staStatus_ = wifiStaStatus();
    phase_     = Phase::ConnFailed;
  }
  draw();
}

void UpdateScreen::onEnter() {
  loadChannel();
  focusItem_         = 0;
  remoteVersion_     = "";
  progress_          = 0;
  lastDrawnProgress_ = 0;

  startWifiConnect();
}

void UpdateScreen::onIdleTick() {
  if (phase_ != Phase::Connecting) return;

  const WifiStaResult r = wifiStaPoll(net_);
  const WifiStaStatus &st = wifiStaStatus();
  if (r == WifiStaResult::Connected) {
    staStatus_ = st;
    phase_ = Phase::Idle;
    draw();
    return;
  }
  if (r == WifiStaResult::Failed) {
    staStatus_ = st;
    wifiEnd();
    WifiProvisioning::notifyUploadSession(false);
    wifiStarted_ = false;
    phase_ = Phase::ConnFailed;
    draw();
    return;
  }
  if (st.revision != lastStaRev_) {
    lastStaRev_ = st.revision;
    staStatus_ = st;
    draw();
  }
}

// ----------------------------------------------------------------------------
//  Drawing
// ----------------------------------------------------------------------------
void UpdateScreen::draw() {
  if (phase_ == Phase::Connecting) {
    drawWifiConnectingView(D_UPDATE_HEADER, staStatus_, false, D_WIFI_UPDATE_FOOTER);
    return;
  }
  if (phase_ == Phase::ConnFailed) {
    drawWifiFailedView(D_UPDATE_HEADER, staStatus_);
    return;
  }

  prepareMenuFrame();
  Font::useBody();
  int y = drawSectionHeader(D_UPDATE_HEADER);

  // ---- Transient / single-message states -----------------------------------

  if (phase_ == Phase::NoCreds) {
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_NO_CREDS_L1);
    y += 14;
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_NO_CREDS_L2);
    display.update();
    return;
  }
  if (phase_ == Phase::Checking) {
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_CHECKING);
    display.update();
    return;
  }
  if (phase_ == Phase::Downloading) {
    Font::useToast();
    u8g2.setCursor((SCREEN_W - u8g2.getUTF8Width(D_UPDATE_INSTALLING)) / 2, 60);
    u8g2.print(D_UPDATE_INSTALLING);
    drawProgressBar(MARGIN_X, 74, SCREEN_W - 2 * MARGIN_X, 10, progress_);
    char pctBuf[8];
    snprintf(pctBuf, sizeof(pctBuf), "%d%%", progress_);
    u8g2.setCursor((SCREEN_W - u8g2.getUTF8Width(pctBuf)) / 2, 102);
    u8g2.print(pctBuf);
    display.update();
    return;
  }
  if (phase_ == Phase::PartitionTooSmall) {
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_PARTITION_TOO_SMALL);
    display.update();
    return;
  }
  if (phase_ == Phase::RebootPrompt) {
    Font::useBold();
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_REBOOT_MSG);
    y += 18;
    Font::useBody();
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_REBOOT_HINT);
    display.update();
    return;
  }

  // ---- Full UI (Idle, ServerFail, UpToDate, UpdateAvailable, DownloadFailed)

  bool hasInstall = (phase_ == Phase::UpdateAvailable ||
                     phase_ == Phase::DownloadFailed);
  int maxItems = hasInstall ? 4 : 3;
  if (focusItem_ >= maxItems) focusItem_ = 0;

  // Version line
  u8g2.setCursor(MARGIN_X, y);
  u8g2.print(D_UPDATE_VERSION_PREFIX);
  u8g2.print(BuildInfo::kFirmwareVersion);
  y += 16;

  // Channel label on its own line
  Font::useBody();
  u8g2.setCursor(MARGIN_X, y);
  u8g2.print(D_UPDATE_CHANNEL_LABEL);
  y += 14;

  // Channel checkboxes
  int cx = MARGIN_X;

  Font::useBody();
  u8g2.setCursor(cx, y);
  u8g2.print(stableChan_ ? "[x] " : "[ ] ");
  cx += u8g2.getUTF8Width("[x] ");
  if (focusItem_ == 0) Font::useBold(); else Font::useBody();
  u8g2.setCursor(cx, y);
  u8g2.print(D_UPDATE_CHAN_STABLE);
  cx += u8g2.getUTF8Width(D_UPDATE_CHAN_STABLE);
  Font::useBody();
  cx += u8g2.getUTF8Width("   ");

  u8g2.setCursor(cx, y);
  u8g2.print(!stableChan_ ? "[x] " : "[ ] ");
  cx += u8g2.getUTF8Width("[x] ");
  if (focusItem_ == 1) Font::useBold(); else Font::useBody();
  u8g2.setCursor(cx, y);
  u8g2.print(D_UPDATE_CHAN_DEV);
  y += 14;


  // Check button
  if (focusItem_ == 2) Font::useBold(); else Font::useBody();
  u8g2.setCursor(MARGIN_X, y);
  u8g2.print(D_UPDATE_BTN_CHECK);
  y += 20;

  // Status line — shown below the check button
  Font::useBody();
  if (phase_ == Phase::ServerFail) {
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_SERVER_FAIL);
    y += 14;
  } else if (phase_ == Phase::UpToDate) {
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_UP_TO_DATE);
    y += 14;
  } else if (phase_ == Phase::UpdateAvailable) {
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_AVAILABLE_PREFIX);
    u8g2.print(remoteVersion_.c_str());
    y += 14;
  } else if (phase_ == Phase::DownloadFailed) {
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_DOWNLOAD_FAILED);
    y += 14;
  }

  // Install button — shown when update is available or after failed download
  if (hasInstall) {
    if (focusItem_ == 3) Font::useBold(); else Font::useBody();
    u8g2.setCursor(MARGIN_X, y);
    u8g2.print(D_UPDATE_BTN_INSTALL);
  }

  display.update();
}

// ----------------------------------------------------------------------------
//  Input
// ----------------------------------------------------------------------------
void UpdateScreen::onButton(const ButtonEvent& e) {
  if (!e.any()) return;

  // Reboot prompt.
  if (phase_ == Phase::RebootPrompt) {
    if (Gestures::isAction(e, ACTION_MENU)) {
      esp_restart();
    }
    return;
  }

  if (phase_ == Phase::Downloading) return;

  if (Gestures::isAction(e, ACTION_HOME)) {
    exitToLibrary();
    return;
  }
  if (Gestures::isAction(e, ACTION_LOCK)) {
    if (wifiStarted_) {
      wifiEnd();
      WifiProvisioning::notifyUploadSession(false);
      wifiStarted_ = false;
    }
    Lock::engage();
    Sleep::enter();
    return;
  }
  if (Gestures::isAction(e, ACTION_ROTATE)) {
    ScreenSettings::toggleScreenRotation();
    draw();
    return;
  }
  if (Gestures::isAction(e, ACTION_DARK_MODE)) {
    ScreenSettings::toggleDarkMode();
    draw();
    return;
  }

  if (phase_ == Phase::ConnFailed) {
    if (Gestures::isAction(e, ACTION_MENU)) {
      startWifiConnect();
    }
    return;
  }

  // Full UI phases only
  const bool fullUi = phase_ == Phase::Idle        ||
                      phase_ == Phase::ServerFail   ||
                      phase_ == Phase::UpToDate     ||
                      phase_ == Phase::UpdateAvailable ||
                      phase_ == Phase::DownloadFailed;
  if (!fullUi) return;

  const ButtonAction act = Gestures::actionFor(e.kind);
  const bool hasInstall = (phase_ == Phase::UpdateAvailable ||
                           phase_ == Phase::DownloadFailed);
  const int itemCount = hasInstall ? 4 : 3;

  if (act == ACTION_NEXT) {
    focusItem_ = (focusItem_ + 1) % itemCount;
    draw();
    return;
  }

  if (act == ACTION_PREV) {
    focusItem_ = (focusItem_ <= 0) ? (itemCount - 1) : (focusItem_ - 1);
    draw();
    return;
  }

  if (act == ACTION_MENU) {
    if (focusItem_ == 0) {
      stableChan_ = true;
      saveChannel();
      draw();

    } else if (focusItem_ == 1) {
      stableChan_ = false;
      saveChannel();
      draw();

    } else if (focusItem_ == 2) {
      // Check: probe + manifest fetch
      phase_ = Phase::Checking;
      draw();
      if (OTA::isUpdateServerReachable()) {
        OtaCheckResult r = OTA::checkAvailable(stableChan_ ? "stable" : "dev");
        if (r.updateAvailable) {
          remoteVersion_ = r.remoteVersion;
          phase_         = Phase::UpdateAvailable;
        } else if (r.remoteVersion.length() > 0) {
          phase_ = Phase::UpToDate;
        } else {
          phase_ = Phase::ServerFail;
        }
      } else {
        phase_ = Phase::ServerFail;
      }
      clearButtonQueue();
      draw();

    } else if (focusItem_ == 3) {
      // Install: download + flash
      progress_          = 0;
      lastDrawnProgress_ = 0;
      phase_             = Phase::Downloading;
      forceNextMenuFrameFull();
      draw();
      OtaDownloadResult r = OTA::download(stableChan_ ? "stable" : "dev",
                                          onDownloadProgress);
      clearButtonQueue();
      if (r.success) {
        // Flash complete — tear down WiFi before showing the reboot prompt.
        // Sleep is now allowed again.
        if (wifiStarted_) {
          wifiEnd();
          WifiProvisioning::notifyUploadSession(false);
          wifiStarted_ = false;
        }
        phase_ = Phase::RebootPrompt;
      } else if (r.partitionTooSmall) {
        phase_ = Phase::PartitionTooSmall;
      } else {
        phase_ = Phase::DownloadFailed;
      }
      forceNextMenuFrameFull();
      draw();
    }
    return;
  }
}
