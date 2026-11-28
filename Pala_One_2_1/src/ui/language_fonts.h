#pragma once
#include <stdint.h>
// Pala Sans: Latin/Cyrillic builds. See font_licenses/.
extern const uint8_t pala_font_sans_r08[];
extern const uint8_t pala_font_sans_b08[];
extern const uint8_t pala_font_sans_r10[];
extern const uint8_t pala_font_sans_b10[];
extern const uint8_t pala_font_sans_r12[];
extern const uint8_t pala_font_sans_b12[];
extern const uint8_t pala_font_sans_r14[];
extern const uint8_t pala_font_sans_b14[];
namespace PalaFonts {
struct Bounds {
  int8_t ascent;
  int8_t descent;
};
} // namespace PalaFonts
extern const uint8_t pala_font_ui_tiny08[];
extern const uint8_t pala_font_ui_small10[];

extern const uint8_t pala_font_ui_digits29[];
