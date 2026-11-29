#include "src/ui/wifi_connect_view.h"

#include <algorithm>
#include <cstdio>

#include "src/config.h"
#include "src/hal/display.h"
#include "src/pure/text_util.h"
#include "src/pure/wifi_status_util.h"
#include "src/state.h"
#include "src/ui/font.h"
#include "src/ui/widgets.h"

namespace {

static constexpr int kGlyphX = MARGIN_X;
static constexpr int kTextX = MARGIN_X + 11;
static constexpr int kSignalBarsW = 15;
static constexpr int kSignalBarsGap = 5;
static constexpr int kFooterY = SCREEN_H - 6;

enum class RowGlyph { Active, Done, Failed, Bullet };

int measureToastFont(const char *s) { return u8g2.getUTF8Width(s); }

void drawRowGlyph(int x, int baselineY, RowGlyph glyph) {
  const int topY = baselineY - 7;
  switch (glyph) {
  case RowGlyph::Active:
    gfx.fillTriangle(x + 1, topY, x + 1, topY + 6, x + 5, topY + 3, 1);
    break;
  case RowGlyph::Done:
    gfx.drawLine(x, topY + 3, x + 2, topY + 5, 1);
    gfx.drawLine(x + 2, topY + 5, x + 6, topY + 1, 1);
    gfx.drawLine(x, topY + 4, x + 2, topY + 6, 1);
    gfx.drawLine(x + 2, topY + 6, x + 6, topY + 2, 1);
    break;
  case RowGlyph::Failed:
    gfx.drawLine(x + 1, topY + 1, x + 5, topY + 5, 1);
    gfx.drawLine(x + 5, topY + 1, x + 1, topY + 5, 1);
    break;
  case RowGlyph::Bullet:
    gfx.fillRect(x + 2, topY + 2, 3, 3, 1);
    break;
  }
}

void drawRowText(int baselineY, RowGlyph glyph, const String &text, int maxW) {
  drawRowGlyph(kGlyphX, baselineY, glyph);
  const String fitted = truncateWithEllipsis(text, maxW, measureToastFont);
  u8g2.setCursor(kTextX, baselineY);
  u8g2.print(fitted.c_str());
}

const char *reasonText(WifiFailReason reason) {
  switch (reason) {
  case WifiFailReason::NotFound:
    return D_WIFI_REASON_NOT_FOUND;
  case WifiFailReason::AuthFailed:
    return D_WIFI_REASON_AUTH;
  case WifiFailReason::ConnectionLost:
    return D_WIFI_REASON_LOST;
  case WifiFailReason::TimedOut:
  case WifiFailReason::None:
    return D_WIFI_REASON_TIMEOUT;
  }
  return D_WIFI_REASON_TIMEOUT;
}

String formatSsidReason(const String &ssid, WifiFailReason reason, int maxW) {
  const String suffix = String(": ") + reasonText(reason);
  if (ssid.length() == 0) {
    return truncateWithEllipsis(String(reasonText(reason)), maxW, measureToastFont);
  }
  const int suffixW = measureToastFont(suffix.c_str());
  const int ssidBudget = std::max(24, maxW - suffixW);
  const String fittedSsid = truncateWithEllipsis(ssid, ssidBudget, measureToastFont);
  return truncateWithEllipsis(fittedSsid + suffix, maxW, measureToastFont);
}

String formatJoiningLine(const WifiStaStatus &status, int maxW) {
  const String prefix = D_WIFI_JOINING_PREFIX;
  if (status.candCount > 1) {
    char candBuf[16];
    snprintf(candBuf, sizeof(candBuf), " (%d/%d)", status.candIdx + 1, status.candCount);
    const String suffix(candBuf);
    const int fixedW = measureToastFont(prefix.c_str()) + measureToastFont(suffix.c_str());
    const int ssidBudget = std::max(24, maxW - fixedW);
    const String fittedSsid = truncateWithEllipsis(status.currentSsid, ssidBudget, measureToastFont);
    return truncateWithEllipsis(prefix + fittedSsid + suffix, maxW, measureToastFont);
  }
  return truncateWithEllipsis(prefix + status.currentSsid + "...", maxW, measureToastFont);
}

String formatCount1(const char *fmt, int a) {
  char buf[96];
  snprintf(buf, sizeof(buf), fmt, a);
  return String(buf);
}

String formatCount2(const char *fmt, int a, int b) {
  char buf[96];
  snprintf(buf, sizeof(buf), fmt, a, b);
  return String(buf);
}

} // namespace

void drawWifiSignalBars(int x, int baselineY, int bars) {
  if (bars < 0)
    bars = 0;
  else if (bars > 4)
    bars = 4;

  static constexpr int kBarHeights[4] = {3, 5, 7, 9};
  for (int i = 0; i < 4; ++i) {
    const int bh = kBarHeights[i];
    const int bx = x + i * 4;
    const int by = baselineY - bh;
    if (i < bars) {
      gfx.fillRect(bx, by, 3, bh, 1);
    } else {
      gfx.drawRect(bx, by, 3, bh, 1);
    }
  }
}

void drawWifiConnectingView(const char *header, const WifiStaStatus &status,
                            bool startingHotspot, const char *footerHint) {
  prepareMenuFrame();
  const int y0 = drawSectionHeader(header) - 1;
  Font::useToast();

  const int textMaxW = SCREEN_W - MARGIN_X - kTextX;
  const int y1 = y0;
  const int y2 = y0 + 16;
  const int barY = y0 + 31;

  if (startingHotspot) {
    if (status.stage == WifiStaStage::Failed) {
      const String &failSsid =
          status.lastFailedSsid.length() > 0 ? status.lastFailedSsid : status.currentSsid;
      drawRowText(y1, RowGlyph::Failed,
                  formatSsidReason(failSsid, status.failReason, textMaxW), textMaxW);
    } else if (status.profileCount > 0) {
      drawRowText(y1, RowGlyph::Done, D_WIFI_SWITCHING_HOTSPOT, textMaxW);
    } else {
      drawRowText(y1, RowGlyph::Bullet, D_WIFI_NO_SAVED_NETS, textMaxW);
    }
    drawRowText(y2, RowGlyph::Active, D_WIFI_STARTING_HOTSPOT, textMaxW);
  } else if (status.stage == WifiStaStage::Scanning) {
    drawRowText(y1, RowGlyph::Active,
                formatCount1(D_WIFI_SCANNING_FMT, status.profileCount), textMaxW);
    drawRowText(y2, RowGlyph::Bullet, D_WIFI_SCAN_SUB, textMaxW);
  } else {
    if (status.lastFailedSsid.length() > 0) {
      drawRowText(y1, RowGlyph::Failed,
                  formatSsidReason(status.lastFailedSsid, status.lastFailReason, textMaxW),
                  textMaxW);
    } else if (status.scanDone && status.scanMatched > 0) {
      drawRowText(y1, RowGlyph::Done,
                  formatCount2(D_WIFI_SCAN_FOUND_FMT, status.scanMatched, status.profileCount),
                  textMaxW);
    } else if (status.scanDone && status.hiddenFallback) {
      drawRowText(y1, RowGlyph::Bullet,
                  formatCount1(D_WIFI_SCAN_NONE_FMT, status.profileCount), textMaxW);
    } else {
      drawRowText(y1, RowGlyph::Done, D_WIFI_SAVED_NETWORK, textMaxW);
    }

    const int bars = wifiRssiToBars(status.currentRssi, status.currentRssiKnown);
    const int row2MaxW =
        (bars >= 0) ? (SCREEN_W - MARGIN_X - kSignalBarsW - kSignalBarsGap - kTextX) : textMaxW;
    drawRowText(y2, RowGlyph::Active, formatJoiningLine(status, row2MaxW), row2MaxW);
    if (bars >= 0) {
      drawWifiSignalBars(SCREEN_W - MARGIN_X - kSignalBarsW, y2, bars);
    }
  }

  const int pct = wifiConnectProgressPct(status.stage, status.profileCount, status.candIdx,
                                         status.candCount, startingHotspot);
  drawProgressBar(MARGIN_X, barY, SCREEN_W - 2 * MARGIN_X, 8, pct);

  if (footerHint && footerHint[0] != '\0') {
    const String fittedFooter =
        truncateWithEllipsis(String(footerHint), SCREEN_W - 2 * MARGIN_X, measureToastFont);
    u8g2.setCursor(MARGIN_X, kFooterY);
    u8g2.print(fittedFooter.c_str());
  }

  display.update();
}

void drawWifiFailedView(const char *header, const WifiStaStatus &status) {
  prepareMenuFrame();
  const int y0 = drawSectionHeader(header) - 1;
  Font::useToast();

  const int textMaxW = SCREEN_W - MARGIN_X - kTextX;
  const int y1 = y0;
  const int y2 = y0 + 16;
  const int y3 = y0 + 31;

  drawRowText(y1, RowGlyph::Failed, D_UPDATE_CONN_FAILED, textMaxW);

  const String &failSsid =
      status.lastFailedSsid.length() > 0 ? status.lastFailedSsid : status.currentSsid;
  drawRowText(y2, RowGlyph::Bullet,
              formatSsidReason(failSsid, status.failReason, textMaxW), textMaxW);

  if (status.profileCount > 1 && status.scanDone) {
    const String scanLine = truncateWithEllipsis(
        formatCount2(D_WIFI_SCAN_FOUND_FMT, status.scanMatched, status.profileCount), textMaxW,
        measureToastFont);
    u8g2.setCursor(kTextX, y3);
    u8g2.print(scanLine.c_str());
  }

  const String backText(D_WIFI_BACK_HINT);
  const int backW = measureToastFont(backText.c_str());
  const int backX = SCREEN_W - MARGIN_X - backW;
  u8g2.setCursor(backX, kFooterY);
  u8g2.print(backText.c_str());

  const int retryMaxW = std::max(24, backX - kSignalBarsGap - kTextX);
  drawRowText(kFooterY, RowGlyph::Active, D_UPDATE_BTN_RETRY, retryMaxW);

  display.update();
}
