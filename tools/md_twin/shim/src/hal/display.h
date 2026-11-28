// Host shim for the firmware's display adapter: a 250x122 1-bit
// framebuffer behind the same `u8g2` global the firmware draws with.
#ifndef PALA_HAL_DISPLAY_H
#define PALA_HAL_DISPLAY_H

#include <Adafruit_GFX.h>
#include <U8g2_for_Adafruit_GFX.h>

#include "src/config.h"

class TwinFramebuffer : public Adafruit_GFX {
public:
  TwinFramebuffer() : Adafruit_GFX(SCREEN_W, SCREEN_H) { clear(); }
  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= SCREEN_W || y >= SCREEN_H) return;
    px[y * SCREEN_W + x] = color ? 1 : 0;
  }
  void clear() { memset(px, 0, sizeof(px)); }
  uint8_t px[SCREEN_W * SCREEN_H];
};

extern TwinFramebuffer gfx;
extern U8G2_FOR_ADAFRUIT_GFX u8g2;

#endif
