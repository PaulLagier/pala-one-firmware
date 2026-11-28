// Host shim: the firmware's font_render.h with every drawGlyph call also
// reported to the twin, so the checker sees which face drew which glyph.
#pragma once
#include <U8g2_for_Adafruit_GFX.h>

void twinCaptureGlyph(U8G2_FOR_ADAFRUIT_GFX& renderer, uint16_t cp);

// renderText names its renderer `renderer`; the macro relies on that.
#define drawGlyph(x, y, cp) drawGlyph(x, y, cp), twinCaptureGlyph(renderer, cp)
#include MD_TWIN_FONT_RENDER
#undef drawGlyph
