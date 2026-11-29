#include "src/hal/display.h"
#include "src/ui/screen_settings.h"

U8G2_FOR_ADAFRUIT_GFX u8g2;
HeltecGFXAdapter gfx(display);

// ============================================================================
//  Drawing primitives
// ============================================================================
void beginPageCanvas(bool clearMem) {
  if (clearMem) display.clearMemory();
  display.landscape();
  if (clearMem && !gfx.isRawColor() && ScreenSettings::darkModeEnabled()) {
    gfx.fillScreen(0);
  }
  u8g2.setFontMode(1);
  u8g2.setForegroundColor(1);
  u8g2.setBackgroundColor(0);
}
