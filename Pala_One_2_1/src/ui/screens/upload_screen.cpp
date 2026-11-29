#include "src/ui/screens/upload_screen.h"

#include <cstring>

#include "src/config.h"
#include "src/hal/display.h"
#include "src/hal/input.h" // resetInputFrontend() — used on exit only
#include "src/hal/wifi.h"
#include "src/hal/wifi_provisioning.h"
#include "src/pure/qr_code.h"
#include "src/pure/text_util.h"
#include "src/state.h" // server
#include "src/storage/library.h"
#include "src/storage/wifi_creds.h"
#include "src/ui/font.h"
#include "src/ui/reader_actions.h"
#include "src/ui/screen_settings.h"
#include "src/ui/screens/library_screen.h"
#include "src/ui/widgets.h"
#include "src/web/screensavers.h" // resetScreensaverUpload()
#include "src/web/upload.h"       // resetBookUpload()

// How long to wait for STA scan + association before falling back to AP. Long
// enough for an async multi-profile scan + 2.4 GHz join; tapping the button
// still switches to the hotspot immediately.
static constexpr uint32_t kStaTimeoutMs = 8000;
static constexpr int kLeftColMaxW = 142;

static int measureUploadFont(const char *s) { return u8g2.getUTF8Width(s); }

static void drawLeftLine(int &y, const char *text, int advanceY) {
  Font::useToast();
  String fitted = truncateWithEllipsis(String(text ? text : ""), kLeftColMaxW, measureUploadFont);
  u8g2.setCursor(MARGIN_X, y);
  u8g2.print(fitted.c_str());
  y += advanceY;
}

static void drawQrCode(int areaX, int areaY, int areaW, int areaH, const char *payload) {
  if (!payload || payload[0] == '\0')
    return;
  const QrMatrix qr = encodeQrText(payload);
  if (!qr.valid)
    return;

  const int maxSide = min(areaW, areaH);
  const int totalMods = qr.size + 4; // >= 2-module white quiet zone on all sides
  int scale = 1;
  if (totalMods * 3 <= maxSide)
    scale = 3;
  else if (totalMods * 2 <= maxSide)
    scale = 2;

  const int boxPx = totalMods * scale;
  const int qx = areaX + (areaW - boxPx) / 2;
  const int qy = areaY + (areaH - boxPx) / 2;

  // Render QR in normal physical polarity (black modules on white card) even in dark mode.
  ScopedNormalPolarity normalPolarity;
  gfx.fillRect(qx, qy, boxPx, boxPx, 0);
  const int ox = qx + 2 * scale;
  const int oy = qy + 2 * scale;
  for (int my = 0; my < qr.size; ++my) {
    for (int mx = 0; mx < qr.size; ++mx) {
      if (qr.get(mx, my)) {
        gfx.fillRect(ox + mx * scale, oy + my * scale, scale, scale, 1);
      }
    }
  }
}

// ---- Drawing --------------------------------------------------------------
static void drawConnecting(const String &ssid) {
  prepareMenuFrame();
  int y = drawSectionHeader(D_UPLOAD_HEADER);

  Font::useBold();
  u8g2.setCursor(MARGIN_X, y);
  u8g2.print(D_UPLOAD_CONNECTING);
  y += 14;

  Font::useBody();
  u8g2.setCursor(MARGIN_X, y);
  u8g2.print(ssid.c_str());
  y += 18;

  Font::useBody();
  u8g2.setCursor(MARGIN_X, y);
  u8g2.print(D_UPLOAD_HOTSPOT_HINT_L1);
  y += 14;
  u8g2.setCursor(MARGIN_X, y);
  u8g2.print(D_UPLOAD_HOTSPOT_HINT_L2);

  display.update();
}

void UploadScreen::draw() {
  prepareMenuFrame();

  int y = drawSectionHeader(D_UPLOAD_HEADER);
  const int qrAreaX = MARGIN_X + kLeftColMaxW + 4;
  const int qrAreaW = SCREEN_W - MARGIN_X - qrAreaX;
  const int qrAreaTop = max(22, y - 13);
  const int qrAreaH = SCREEN_H - 2 - qrAreaTop;

  char qrPayload[140] = {0};
  if (net_.mode == WifiMode::Station) {
    drawLeftLine(y, D_UPLOAD_CONNECTED, 11);
    drawLeftLine(y, net_.staSsid.c_str(), 15);
    drawLeftLine(y, D_UPLOAD_OPEN, 11);
    drawLeftLine(y, net_.primaryUrl.c_str(), 11);
    if (net_.fallbackUrl.length() > 0) {
      drawLeftLine(y, net_.fallbackUrl.c_str(), 11);
    }
    const String &qrUrl = net_.fallbackUrl.length() > 0 ? net_.fallbackUrl : net_.primaryUrl;
    snprintf(qrPayload, sizeof(qrPayload), "%s", qrUrl.c_str());
  } else {
    drawLeftLine(y, D_UPLOAD_WIFI, 11);
    drawLeftLine(y, net_.apSsid, 15);
    drawLeftLine(y, D_UPLOAD_PASSWORD, 11);
    drawLeftLine(y, net_.apPass, 15);
    drawLeftLine(y, D_UPLOAD_OPEN, 11);
    drawLeftLine(y, net_.primaryUrl.c_str(), 11);

    if (net_.apPass[0] != '\0' && strcmp(net_.apPass, "(none)") != 0) {
      if (formatWifiQrPayload(net_.apSsid, net_.apPass, qrPayload, sizeof(qrPayload)) == 0) {
        snprintf(qrPayload, sizeof(qrPayload), "%s", net_.primaryUrl.c_str());
      }
    } else {
      snprintf(qrPayload, sizeof(qrPayload), "%s", net_.primaryUrl.c_str());
    }
  }

  drawQrCode(qrAreaX, qrAreaTop, qrAreaW, qrAreaH, qrPayload);
  display.update();
}

void UploadScreen::touchActivity() {
  if (phase_ == Phase::Ready) {
    startedMs_ = millis();
  }
}

void notifyWebActivity() {
  g_uploadScreen.touchActivity();
}

// ---- Lifecycle ------------------------------------------------------------
void UploadScreen::onEnter() {
  beginSession();
}

void UploadScreen::beginSession() {
  resetBookUpload();
  resetScreensaverUpload();

  // Tell WifiProvisioning to keep its hands off the radio for the duration
  // of the session — set BEFORE wifiStaBegin so a same-tick
  // WifiProvisioning::loop() can't race the WiFi.begin() we're about to fire.
  WifiProvisioning::notifyUploadSession(true);

  if (wifiStaBegin()) {
    phase_ = Phase::ConnectingSta;
    staStartedMs_ = millis();
    String label = WifiCreds::ssid();
    const int n = WifiCreds::count();
    if (n > 1) {
      label += " (+" + String(n - 1) + ")";
    }
    drawConnecting(label);
  } else {
    // No stored creds — straight to AP, no point showing a splash for a
    // path we know will time out.
    net_ = wifiBeginAccessPoint();
    enterReady();
  }
}

void UploadScreen::enterReady() {
  phase_ = Phase::Ready;
  startedMs_ = millis();
  server.begin();
  draw();
}

void UploadScreen::fallbackToAp() {
  wifiStaAbort();
  net_ = wifiBeginAccessPoint();
  enterReady();
}

void UploadScreen::stopSessionToLibrary() {
  server.stop();
  wifiEnd();
  WifiProvisioning::notifyUploadSession(false);

  resetBookUpload();
  resetScreensaverUpload();

  loadBooks();
  // Discard the exit-click so it doesn't leak into the library screen as a
  // menu selection.
  resetInputFrontend();
  nextScreen = &g_libraryScreen;
}

// ---- Per-iteration input + tick -------------------------------------------
void UploadScreen::onButton(const ButtonEvent &e) {
  if (!e.any())
    return;


  // Any tap during the connecting splash means "use the hotspot instead".
  if (phase_ == Phase::ConnectingSta) {
    fallbackToAp();
    return;
  }

  const ButtonAction act = Gestures::actionFor(e.kind);
  if (act == ACTION_HOME) {
    stopSessionToLibrary();
    return;
  }
  if (act == ACTION_ROTATE) {
    ScreenSettings::toggleScreenRotation();
    draw();
  }
  if (act == ACTION_DARK_MODE) {
    ScreenSettings::toggleDarkMode();
    draw();
  }
}

void UploadScreen::onIdleTick() {
  // The main loop ticks once after onButton and before applying nextScreen.
  // Do not start a radio after an exit/cancel requested in that same tick.
  if (nextScreen)
    return;
  if (phase_ == Phase::ConnectingSta) {
    WifiStaResult r = wifiStaPoll(net_);
    if (r == WifiStaResult::Connected) {
      enterReady();
      return;
    }
    if (r == WifiStaResult::Failed || (uint32_t)(millis() - staStartedMs_) > kStaTimeoutMs) {
      fallbackToAp();
      return;
    }
    return; // still associating — server isn't up yet
  }

  server.handleClient();
  if ((uint32_t)(millis() - startedMs_) > UPLOAD_AUTO_EXIT_MS) {
    stopSessionToLibrary();
  }
}
