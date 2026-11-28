// Host shim: just enough Arduino `Print` + `Adafruit_GFX` for
// U8g2_for_Adafruit_GFX to draw into the twin's framebuffer.
#ifndef MD_TWIN_ADAFRUIT_GFX_H
#define MD_TWIN_ADAFRUIT_GFX_H

#include <cstddef>
#include <cstdint>
#include <cstring>

class Print;
// Called before every Print::print(const char*) so the twin can record
// which font drew which text (see twin_platform.cpp).
extern void (*g_twinPrintHook)(Print* p, const char* s);

class Print {
public:
  virtual ~Print() = default;
  virtual size_t write(uint8_t c) = 0;
  size_t print(const char* s) {
    if (!s) return 0;
    if (g_twinPrintHook) g_twinPrintHook(this, s);
    size_t n = 0;
    while (*s) n += write((uint8_t)*s++);
    return n;
  }
};

class Adafruit_GFX {
public:
  Adafruit_GFX(int16_t w, int16_t h) : w_(w), h_(h) {}
  virtual ~Adafruit_GFX() = default;
  virtual void drawPixel(int16_t x, int16_t y, uint16_t color) = 0;
  void drawFastHLine(int16_t x, int16_t y, int16_t len, uint16_t color) {
    for (int16_t i = 0; i < len; i++) drawPixel(x + i, y, color);
  }
  void drawFastVLine(int16_t x, int16_t y, int16_t len, uint16_t color) {
    for (int16_t i = 0; i < len; i++) drawPixel(x, y + i, color);
  }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    for (int16_t j = 0; j < h; j++) drawFastHLine(x, y + j, w, color);
  }
  int16_t width() const { return w_; }
  int16_t height() const { return h_; }

private:
  int16_t w_, h_;
};

#endif
