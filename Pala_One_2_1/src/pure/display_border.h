#ifndef PALA_PURE_DISPLAY_BORDER_H
#define PALA_PURE_DISPLAY_BORDER_H

#include <stdint.h>

// Full-refresh SPI border register command + parameter byte for the panel's
// non-active outer rim (VBD). Fast/partial refreshes keep the panel's neutral
// border setting (VCOM / floating) so page turns do not flash the rim.
struct DisplayBorderCommand {
  uint8_t cmd;
  uint8_t data;
};

enum class DisplayPanel : uint8_t {
  V1_1_LCMEN2R13EFC1,
  V1_2_E0213A367,
};

inline constexpr DisplayBorderCommand fullBorderCommand(DisplayPanel panel, bool dark) {
  if (panel == DisplayPanel::V1_1_LCMEN2R13EFC1) {
    // R50H (CDI): VBD[7:6] selects LUTWB (01 -> 0x77, black) or LUTBW (10 -> 0xB7, white)
    // while preserving DDX[5:4]=11 and CDI[3:0]=0111 (B/W full-refresh default 0x37).
    return {0x50, static_cast<uint8_t>(dark ? 0x77 : 0xB7)};
  }
  // SSD1682 0x3C (Border Waveform Control): 0x00 selects LUT0 (black), 0x01 LUT1 (white).
  return {0x3C, static_cast<uint8_t>(dark ? 0x00 : 0x01)};
}

#endif // PALA_PURE_DISPLAY_BORDER_H
