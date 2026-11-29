#ifndef PALA_STATE_H
#define PALA_STATE_H

#include <Arduino.h>
#include <heltec-eink-modules.h>
#include <WebServer.h>
#include <Preferences.h>
#include <LittleFS.h>

#include "src/config.h"
#include "src/pure/display_border.h"
#include "src/pure/paginator.h"     // LayoutMetrics

// Use LittleFS as the project's filesystem. Defined AFTER FS.h has declared
// `class FS`, so the macro doesn't collide with that class name.
#define FS LittleFS

// ============================================================================
//  Globals (definitions live in state.cpp)
// ============================================================================
extern WebServer server;
extern Preferences prefs;

extern char AP_SSID[24];
extern const char* AP_PASS;

// Pick the right Heltec display class based on the env-selected build flag.
// Set in platformio.ini: [env:wireless-paper-v1_2] / [env:wireless-paper-v1_1].
// The default branch covers IDE IntelliSense (which parses without PIO env
// flags); real builds always come through pio with one of the flags set.
#if defined(DISPLAY_V1_1)
  using EInkDisplayBase = EInkDisplay_WirelessPaperV1_1;
#else  // DISPLAY_V1_2 or IntelliSense fallback
  using EInkDisplayBase = EInkDisplay_WirelessPaperV1_2;
#endif

// Thin composition facade around EInkDisplayBase that configures the panel's
// outer border (VBD) for full refreshes so dark mode turns the physical rim
// black too, while keeping fast (partial) refreshes on the neutral border.
class PalaEInkDisplay {
public:
  void setDarkBorder(bool dark) { darkBorder_ = dark; }

  void drawPixel(int16_t x, int16_t y, uint16_t color) { panel_.drawPixel(x, y, color); }
  // Fills only the local frame buffer; the panel RAM is written on update().
  void fillMemory(uint16_t color) { panel_.fillMemory(color); }
  void landscape() { panel_.landscape(); }
  void fastmodeOn() { panel_.fastmodeOn(); }

  void fastmodeOff() {
    panel_.fastmodeOff();
#if !defined(PALA_SIM)
    panel_.applyFullBorder(darkBorder_);
#endif
  }

  void update() {
#if !defined(PALA_SIM)
    ensureFullBorder();
#endif
    panel_.update();
  }

  void clear() {
#if !defined(PALA_SIM)
    ensureFullBorder();
    if (darkBorder_) {
      panel_.setBackgroundColor(BLACK);
      panel_.clear();
      panel_.setBackgroundColor(WHITE);
      return;
    }
#endif
    panel_.clear();
  }

private:
#if !defined(PALA_SIM)
  class PanelAccess : public EInkDisplayBase {
  public:
    bool isModeUnset() const { return fastmode_state == Fastmode::NOT_SET; }
    bool isFullMode() const { return fastmode_state == Fastmode::OFF; }

    void fillMemory(uint16_t color);

    void applyFullBorder(bool dark) {
#if defined(DISPLAY_V1_1)
      const DisplayBorderCommand b = fullBorderCommand(DisplayPanel::V1_1_LCMEN2R13EFC1, dark);
#else
      const DisplayBorderCommand b = fullBorderCommand(DisplayPanel::V1_2_E0213A367, dark);
#endif
      sendCommand(b.cmd);
      sendData(b.data);
    }

  protected:
    // The library sends one SPI transaction per byte at 2 MHz; these send
    // each frame as a single transaction with the same command sequence.
    void sendImageData() override;
    void sendBlankImageData() override;

  private:
    void sendBuffer(uint8_t command, const uint8_t *data, uint16_t length);
    void sendFill(uint8_t command, uint8_t value, uint16_t length);
  };

  void ensureFullBorder() {
    if (panel_.isModeUnset()) {
      fastmodeOff();
    } else if (panel_.isFullMode()) {
      panel_.applyFullBorder(darkBorder_);
    }
  }

  PanelAccess panel_;
#else
  EInkDisplayBase panel_;
#endif

  bool darkBorder_ = false;
};

using EInkDisplay = PalaEInkDisplay;

extern EInkDisplay display;

#endif  // PALA_STATE_H
