#include "test_framework.h"
#include "pure/display_border.h"

TEST_CASE("V1.2 E0213A367 full-refresh border commands select LUT0 (black) or LUT1 (white)") {
  const DisplayBorderCommand light = fullBorderCommand(DisplayPanel::V1_2_E0213A367, false);
  CHECK_EQ((int)light.cmd, 0x3C);
  CHECK_EQ((int)light.data, 0x01);

  const DisplayBorderCommand dark = fullBorderCommand(DisplayPanel::V1_2_E0213A367, true);
  CHECK_EQ((int)dark.cmd, 0x3C);
  CHECK_EQ((int)dark.data, 0x00);
}

TEST_CASE("V1.1 LCMEN2R13EFC1 full-refresh border commands preserve DDX/CDI and swap VBD LUT") {
  const DisplayBorderCommand light = fullBorderCommand(DisplayPanel::V1_1_LCMEN2R13EFC1, false);
  CHECK_EQ((int)light.cmd, 0x50);
  CHECK_EQ((int)light.data, 0xB7);
  CHECK_EQ((int)(light.data & 0x3F), 0x37); // DDX[1:0]=11, CDI[3:0]=0111
  CHECK_EQ((int)(light.data >> 6), 0b10);   // VBD=10 (LUTBW -> white)

  const DisplayBorderCommand dark = fullBorderCommand(DisplayPanel::V1_1_LCMEN2R13EFC1, true);
  CHECK_EQ((int)dark.cmd, 0x50);
  CHECK_EQ((int)dark.data, 0x77);
  CHECK_EQ((int)(dark.data & 0x3F), 0x37); // DDX[1:0]=11, CDI[3:0]=0111
  CHECK_EQ((int)(dark.data >> 6), 0b01);   // VBD=01 (LUTWB -> black)
}
