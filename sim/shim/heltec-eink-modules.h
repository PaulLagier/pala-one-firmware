// Stand-in for todd-herbert/heltec-eink-modules: only the surface the
// firmware uses. The panel memory is a 1-bit buffer handed to the simulated
// device on update().
#ifndef SIM_HELTEC_EINK_MODULES_H
#define SIM_HELTEC_EINK_MODULES_H

#include <cstring>
#include "Arduino.h"

#define BLACK 0x0000
#define WHITE 0xFFFF

class SimEInkDisplay {
public:
  SimEInkDisplay() { clearMemory(); }
  void drawPixel(int16_t x, int16_t y, uint16_t color) {
    if (x < 0 || y < 0 || x >= sim::kPanelW || y >= sim::kPanelH) return;
    ink_[y * sim::kPanelW + x] = (color == BLACK) ? 1 : 0;
  }
  void clearMemory() { fillMemory(WHITE); }
  void fillMemory(uint16_t color) { std::memset(ink_, color == BLACK ? 1 : 0, sizeof ink_); }
  // Wipes the panel with a full refresh, as the library does.
  void clear() {
    clearMemory();
    sim::panelPresent(ink_, true);
  }
  void update() { sim::panelPresent(ink_, !fast_); }
  void fastmodeOn() { fast_ = true; }
  void fastmodeOff() { fast_ = false; }
  void landscape() {}
  void portrait() {}
  int16_t width() const { return sim::kPanelW; }
  int16_t height() const { return sim::kPanelH; }

private:
  uint8_t ink_[sim::kPanelW * sim::kPanelH];
  bool fast_ = false;
};

class EInkDisplay_WirelessPaperV1_1 : public SimEInkDisplay {};
class EInkDisplay_WirelessPaperV1_2 : public SimEInkDisplay {};

namespace Platform {
inline void prepareToSleep() {}
}

#endif
