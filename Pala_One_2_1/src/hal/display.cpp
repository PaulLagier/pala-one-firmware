#include "src/hal/display.h"

#include <cstring>

U8G2_FOR_ADAFRUIT_GFX u8g2;
HeltecGFXAdapter gfx(display);

// ============================================================================
//  Drawing primitives
// ============================================================================
void beginPageCanvas(bool clearMem) {
  if (clearMem) gfx.fillScreen(0);
  display.landscape();
  u8g2.setFontMode(1);
  u8g2.setForegroundColor(1);
  u8g2.setBackgroundColor(0);
}

// ============================================================================
//  Panel transfers
// ============================================================================
#if !defined(PALA_SIM)
namespace {
// GxEPD2's default clock for these panel families.
const SPISettings kFrameSpi(4000000, MSBFIRST, SPI_MODE0);
}  // namespace

void PalaEInkDisplay::PanelAccess::fillMemory(uint16_t color) {
  begin();
  std::memset(page_black, color == WHITE ? 0xFF : 0x00, page_bytecount);
}

void PalaEInkDisplay::PanelAccess::sendBuffer(uint8_t command, const uint8_t *data,
                                              uint16_t length) {
  sendCommand(command);
  display_spi->beginTransaction(kFrameSpi);
  digitalWrite(pin_dc, HIGH);
  digitalWrite(pin_cs, LOW);
  display_spi->writeBytes(data, length);
  digitalWrite(pin_cs, HIGH);
  display_spi->endTransaction();
}

void PalaEInkDisplay::PanelAccess::sendFill(uint8_t command, uint8_t value, uint16_t length) {
  sendCommand(command);
  display_spi->beginTransaction(kFrameSpi);
  digitalWrite(pin_dc, HIGH);
  digitalWrite(pin_cs, LOW);
  display_spi->writePattern(&value, 1, length);
  digitalWrite(pin_cs, HIGH);
  display_spi->endTransaction();
}

// Command sequences mirror the library's E0213A367 (SSD-style: 0x24 new,
// 0x26 old) and LCMEN2R13EFC1 (Fitipower: 0x13 new, 0x10 old) versions.
#if defined(DISPLAY_V1_1)
static constexpr uint8_t kNewRam = 0x13, kOldRam = 0x10;
#else
static constexpr uint8_t kNewRam = 0x24, kOldRam = 0x26;
#endif

void PalaEInkDisplay::PanelAccess::sendImageData() {
#if PALA_DIAGNOSTICS
  const uint32_t started = micros();
#endif
#if defined(DISPLAY_V1_1)
  // No partial-window support on this controller: always the whole frame.
  const uint16_t length = BaseDisplay::panel_height * BaseDisplay::panel_width / 8;
#else
  const uint16_t length = pagefile_length;
#endif
  if (fastmode_state == OFF) {
    sendBuffer(kNewRam, page_black, length);
    sendBuffer(kOldRam, page_black, length);
  } else {
    sendBuffer(fastmode_secondpass ? kOldRam : kNewRam, page_black, length);
  }
#if PALA_DIAGNOSTICS
  Serial.printf("[perf] panel tx_us=%lu bytes=%u\n", (unsigned long)(micros() - started),
                unsigned(fastmode_state == OFF ? 2 * length : length));
#endif
#if defined(DISPLAY_V1_1)
  while (digitalRead(pin_busy) == LOW)  // busy is active-low on this controller
    yield();
#endif
}

void PalaEInkDisplay::PanelAccess::sendBlankImageData() {
  const uint8_t blank = (default_color & WHITE) ? 0xFF : 0x00;
  const uint16_t length = BaseDisplay::panel_height * BaseDisplay::panel_width / 8;
  sendFill(kNewRam, blank, length);
  if (fastmode_state == OFF || fastmode_state == NOT_SET)
    sendFill(kOldRam, blank, length);
#if defined(DISPLAY_V1_1)
  while (digitalRead(pin_busy) == LOW)
    yield();
#endif
}
#endif  // !PALA_SIM
