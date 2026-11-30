#include "src/ui/font.h"
#include "src/ui/font_render.h"

#include <string.h> // memcpy
#include <U8g2_for_Adafruit_GFX.h>

#include "src/config.h"
#include "src/hal/display.h"  // u8g2, gfx
#include "src/pure/md_style.h" // forEachMdStyleRun, mdStripControls
#include "src/state.h"        // prefs
#include "src/ui/statusbar.h" // Statusbar::reserveH

// Extended Latin/Cyrillic faces preserve the saved family IDs.
// Source attribution and licenses live in ui/font_licenses/.
#include "src/ui/language_fonts.h"
// Helvetica oblique tables for markdown italic / bold-italic.
#include "helvetica_italic_u8g2_fonts.h"

namespace Font {

// File-private font tables. The rest of the codebase only ever sees the
// role accessors (useBody, useBold, ...).
static const uint8_t *s_body = pala_font_sans_r08;
static const uint8_t *s_bold = pala_font_sans_b08;
static const uint8_t *s_italic = u8g2_font_helvI08_te;
static const uint8_t *s_boldItalic = u8g2_font_helvBI08_te;
// _tf = ASCII only. Translated strings must NOT use these — see font.h.
static const uint8_t *s_uiSmall = u8g2_font_6x10_tf;
// Page/status counters use the existing compact numeric face.
static const uint8_t *s_uiTiny = pala_font_ui_tiny08;
// Extended Latin/Cyrillic toast face, independent of the reading family.
static const uint8_t *s_toast = pala_font_sans_r08;

// Owned settings.
//   s_size    — body font size (8/10/12/14). Out-of-set values fall back to 10.
//   s_lineGap — extra px between body lines, [0, 4].
//   s_family  — body face family. Drives which table set applyBodySize picks.
//   s_bionic  — render body text in "bionic reading" mode (bold prefix of
//               each word). Hooked into text.cpp's draw path; the paginator
//               picks it up via measureBionicWord.
static int s_size = 10;
static int s_lineGap = 0;
static Family s_family = Family::Helvetica;
static bool s_markdown = false;
static bool s_bionic = false;
static bool s_halfGaps = false;

// Layout-metrics cache. Invalid after the mutators below; recomputed on the
// next bodyLayout() call.
static LayoutMetrics s_layout;
static bool s_layoutValid = false;
// Markdown quote / list indent step and the gap after a list label, in
// body-face pixels. Cached with s_layout.
static int s_mdIndentStep = 0;
static int s_mdLabelGap = 0;

// NVS keys — file-private; nothing outside font.cpp should reference them.
static constexpr const char *kKeyBodySize = "cfg_font";
static constexpr const char *kKeyLineGap = "cfg_lgap";
static constexpr const char *kKeyFamily = "cfg_font_fam";
static constexpr const char *kKeyBionic = "cfg_bionic";
static constexpr const char *kKeyHalfGaps = "cfg_hgap";

// Pick the (regular, bold, italic, bold-italic) set for a given size +
// family. Centralized so applyBodySize and applyFamily share one switch.
// Returns true if `sz` was in the supported set; out params are always set
// (10pt fallback otherwise). OpenDyslexic has no italic tables, so its
// italic outs repeat body/bold (markdown styling is off for that family).
static bool pickFaces(int sz, Family fam, const uint8_t *&outBody, const uint8_t *&outBold,
                      const uint8_t *&outItalic, const uint8_t *&outBoldItalic) {
  if (fam == Family::OpenDyslexic) {
    bool known = true;
    switch (sz) {
    case 8:
      outBody = pala_font_dys_r08;
      outBold = pala_font_dys_b08;
      break;
    case 10:
      outBody = pala_font_dys_r10;
      outBold = pala_font_dys_b10;
      break;
    case 12:
      outBody = pala_font_dys_r12;
      outBold = pala_font_dys_b12;
      break;
    case 14:
      outBody = pala_font_dys_r14;
      outBold = pala_font_dys_b14;
      break;
    default:
      outBody = pala_font_dys_r10;
      outBold = pala_font_dys_b10;
      known = false;
    }
    outItalic = outBody;
    outBoldItalic = outBold;
    return known;
  }
  switch (sz) {
  case 8:
    outBody = pala_font_sans_r08;
    outBold = pala_font_sans_b08;
    outItalic = u8g2_font_helvI08_te;
    outBoldItalic = u8g2_font_helvBI08_te;
    return true;
  case 10:
    outBody = pala_font_sans_r10;
    outBold = pala_font_sans_b10;
    outItalic = u8g2_font_helvI10_te;
    outBoldItalic = u8g2_font_helvBI10_te;
    return true;
  case 12:
    outBody = pala_font_sans_r12;
    outBold = pala_font_sans_b12;
    outItalic = u8g2_font_helvI12_te;
    outBoldItalic = u8g2_font_helvBI12_te;
    return true;
  case 14:
    outBody = pala_font_sans_r14;
    outBold = pala_font_sans_b14;
    outItalic = u8g2_font_helvI14_te;
    outBoldItalic = u8g2_font_helvBI14_te;
    return true;
  default:
    outBody = pala_font_sans_r10;
    outBold = pala_font_sans_b10;
    outItalic = u8g2_font_helvI10_te;
    outBoldItalic = u8g2_font_helvBI10_te;
    return false;
  }
}

// In-memory body-size apply: select font tables + invalidate the layout
// cache. Any out-of-set size falls back to 10. Does NOT persist — public
// callers go through setBodySize() / loadSettings().
static void applyBodySize(int sz) {
  if (!pickFaces(sz, s_family, s_body, s_bold, s_italic, s_boldItalic))
    sz = 10;
  s_size = sz;
  s_layoutValid = false;
}

// In-memory family apply: refresh the face set for the current size under
// the new family. Does NOT persist.
static void applyFamily(Family fam) {
  s_family = fam;
  // pickFaces always writes the out params; current s_size determines the
  // size half of the (size, family) lookup.
  (void)pickFaces(s_size, s_family, s_body, s_bold, s_italic, s_boldItalic);
  s_layoutValid = false;
}

// In-memory line-gap apply: clamp + invalidate the layout cache. Does NOT
// persist — public callers go through setLineGap() / loadSettings().
static void applyLineGap(int gap) {
  if (gap < 0)
    gap = 0;
  if (gap > 4)
    gap = 4;
  s_lineGap = gap;
  s_layoutValid = false;
}

void useMenu() { u8g2.setFont(pala_font_sans_r10); }
void useMenuBold() { u8g2.setFont(pala_font_sans_b10); }
void useBody() { useTransparentFace(u8g2, s_body); }
void useBold() { useTransparentFace(u8g2, s_bold); }
void useToast() { u8g2.setFont(s_toast); }
void useUiSmall() { u8g2.setFont(s_uiSmall); }
void useUiTiny() { u8g2.setFont(s_uiTiny); }
void useAppLarge() { u8g2.setFont(pala_font_sans_b14); }

// Markdown bold / italic is active only for .md books under Helvetica with
// bionic off: bionic prefixes would collide with it, and OpenDyslexic has no
// italic tables. Plain .txt keeps literal asterisks.
static bool markdownStyleActive() {
  return s_markdown && s_family == Family::Helvetica && !s_bionic;
}

// The Helvetica italic tables cover Latin-1 only; a run with a glyph they
// lack (Cyrillic, extended Latin) falls back to the upright face.
static bool faceCovers(const char *text, int length) {
  for (size_t index = 0; index < size_t(length);) {
    uint32_t cp;
    index += PalaUtf8::decode(text, size_t(length), index, cp);
    if (cp > 0xFFFF || !u8g2_IsGlyph(&u8g2.u8g2, uint16_t(cp)))
      return false;
  }
  return true;
}

static void useMdFace(bool bold, bool italic, const char *run, int runLength) {
  if (italic) {
    useTransparentFace(u8g2, bold ? s_boldItalic : s_italic);
    if (faceCovers(run, runLength))
      return;
  }
  useTransparentFace(u8g2, bold ? s_bold : s_body);
}

const LayoutMetrics &bodyLayout() {
  if (!s_layoutValid) {
    useBody();
    // Tight ASCII bounds of both weights. Accents/extended glyphs enlarge
    // individual pages below; unrelated rare glyphs no longer pad every line.
    static constexpr PalaFonts::Bounds compact[2][4] = {{{9, -2}, {12, -3}, {13, -4}, {14, -4}},
                                                        {{10, -3}, {12, -4}, {14, -5}, {17, -5}}};
    const int index = s_size == 8 ? 0 : s_size == 12 ? 2 : s_size == 14 ? 3 : 1;
    const auto bounds = compact[s_family == Family::OpenDyslexic ? 1 : 0][index];
    s_layout.ascent = bounds.ascent;
    s_layout.descent = bounds.descent;
    completePageLayout(s_layout);
    s_mdLabelGap = renderText(u8g2, " ", 1) * 3 / 2;
    s_mdIndentStep = renderText(u8g2, "0.", 2) + s_mdLabelGap;
    s_layoutValid = true;
  }
  return s_layout;
}

void completePageLayout(LayoutMetrics &m) {
  // One clear pixel even between the deepest and highest neighboring glyphs.
  m.lineH = m.ascent - m.descent + 1 + s_lineGap;
  m.paragraphGapH = s_halfGaps ? max(1, m.lineH / 2) : m.lineH;
  m.maxWidth = SCREEN_W - MARGIN_X * 2;
  const int height = SCREEN_H - TOP_PAD - BOT_PAD - Statusbar::reserveH();
  m.maxLines = max(1, height / m.lineH);
}
void includeTextBounds(LayoutMetrics &m, const char *text, size_t length) {
  for (size_t index = 0; index < length;) {
    uint32_t cp;
    index += PalaUtf8::decode(text, length, index, cp);
    if (!PalaUtf8::combining(cp))
      while (index < length) {
        uint32_t mark;
        const auto bytes = PalaUtf8::decode(text, length, index, mark);
        const auto composed = PalaUtf8::compose(cp, mark);
        if (!composed)
          break;
        cp = composed;
        index += bytes;
      }
    if (cp <= 126)
      continue; // compact bounds cover ASCII in every face; controls draw nothing
    useBody();
    glyphVerticalBounds(u8g2, cp, m.ascent, m.descent);
    if (s_bionic || markdownStyleActive()) {
      useBold();
      glyphVerticalBounds(u8g2, cp, m.ascent, m.descent);
    }
    if (markdownStyleActive())
      for (const uint8_t *face : {s_italic, s_boldItalic}) {
        useTransparentFace(u8g2, face);
        glyphVerticalBounds(u8g2, cp, m.ascent, m.descent);
      }
  }
  useBody();
}

void loadSettings() {
  int famVal = prefs.getInt(kKeyFamily, 0);
  applyFamily(famVal == 1 ? Family::OpenDyslexic : Family::Helvetica);
  applyBodySize(prefs.getInt(kKeyBodySize, 10));
  applyLineGap(prefs.getInt(kKeyLineGap, 0));
  s_bionic = (prefs.getInt(kKeyBionic, 0) != 0);
  // Public key wins; retain the earlier local boolean preference on upgrade.
  s_halfGaps = (prefs.getInt(kKeyHalfGaps, prefs.getBool("cfg_half_gaps", false) ? 1 : 0) != 0);
}

void setBodySize(int sz) {
  applyBodySize(sz);
  prefs.putInt(kKeyBodySize, s_size); // s_size reflects validation fallback
}

void setLineGap(int gap) {
  applyLineGap(gap);
  prefs.putInt(kKeyLineGap, s_lineGap); // s_lineGap reflects clamp
}

void setFamily(Family fam) {
  applyFamily(fam);
  prefs.putInt(kKeyFamily, fam == Family::OpenDyslexic ? 1 : 0);
}

void setBionic(bool on) {
  if (s_bionic == on)
    return;
  s_bionic = on;
  // Layout cache is unchanged (per-line height/width-budget don't move), but
  // the on-disk page cache is stamped with the bionic flag so it'll reject
  // any stale entries on the next load — no explicit invalidation needed.
  prefs.putInt(kKeyBionic, on ? 1 : 0);
}

void setHalfParagraphGaps(bool on) {
  if (s_halfGaps == on)
    return;
  s_halfGaps = on;
  // Changing paragraph height changes page layout so drop the
  // cached metrics and invalidate caches.
  s_layoutValid = false;
  prefs.putInt(kKeyHalfGaps, on ? 1 : 0);
}

void setMarkdownEnabled(bool on) { s_markdown = on; }
bool markdownEnabled() { return s_markdown; }

int currentBodySize() { return s_size; }
int currentLineGap() { return s_lineGap; }
Family currentFamily() { return s_family; }
bool bionicEnabled() { return s_bionic; }
bool halfParagraphGapsEnabled() { return s_halfGaps; }

PageCacheLayout layoutForCache() {
  // Statusbar reserve goes into the cache stamp too — toggling between
  // Full / Minimal / Hidden modes changes the page's text area (and
  // therefore `maxLines`), which shifts every page boundary in the cached
  // offset table. See Statusbar::setMode and page_cache.cpp's magic history.
  return PageCacheLayout{
      /*bodySize        =*/s_size,
      /*lineGap         =*/s_lineGap,
      /*family          =*/(uint8_t)s_family,
      /*bionic          =*/(uint8_t)(s_bionic ? 1 : 0),
      /*halfGaps        =*/(uint8_t)(s_halfGaps ? 1 : 0),
      /*statusbarReserve=*/(uint8_t)Statusbar::reserveH(),
  };
}

// ----------------------------------------------------------------------------
//  Bionic helpers — UTF-8-aware. Same prefix policy as Kevin's fork:
//    chars ≤ 3 → 1 strong char; otherwise chars/2 clamped to [1, 4].
//  Punctuation-only words (no ASCII alnum / non-ASCII lead byte) get 0 so
//  we don't bold things like "—" or "...".
// ----------------------------------------------------------------------------

int bionicPrefixBytes(const char *word, int byteLen) {
  return PalaUtf8::bionicPrefixBytes(word, byteLen);
}

// Walk a body-text line and call `onPart` for each maximal stretch of
// either non-space bytes (one word) or space bytes (one space run). For
// non-space stretches, `isWord` is true. Used by both the measure and the
// draw entry points so the segmentation logic only lives here.
template <typename Fn> static void forEachLineSegment(const char *line, Fn onPart) {
  if (!line)
    return;
  int i = 0;
  while (line[i]) {
    int start = i;
    bool space = (line[i] == ' ');
    while (line[i] && ((line[i] == ' ') == space))
      i++;
    int len = i - start;
    onPart(line + start, len, !space);
  }
}

// Shared glyph traversal keeps width and ink identical, including canonical
// accents, intermediate overhangs and uncomposed Cyrillic stress marks.
static int measureSlice(const char *src, int len) {
  return len > 0 ? renderText(u8g2, src, size_t(len)) : 0;
}
static void printSlice(int x, int y, const char *src, int len) {
  if (len > 0)
    renderText(u8g2, src, size_t(len), x, y, true);
}

// Positive x-offset of the first glyph (0 if none / negative). Italic faces
// typically sit +1..+4 of the cursor; used as a draw-only left nudge.
static int firstGlyphXOff(const char* src, int len) {
  if (!src || len <= 0) return 0;
  uint8_t b0 = (uint8_t)src[0];
  uint16_t enc = 0;
  if (b0 < 0x80) enc = b0;
  else if ((b0 & 0xE0) == 0xC0 && len >= 2)
    enc = (uint16_t)(((b0 & 0x1F) << 6) | ((uint8_t)src[1] & 0x3F));
  else if ((b0 & 0xF0) == 0xE0 && len >= 3)
    enc = (uint16_t)(((b0 & 0x0F) << 12)
                     | (((uint8_t)src[1] & 0x3F) << 6)
                     | ((uint8_t)src[2] & 0x3F));
  if (enc == 0) return 0;
  u8g2_GetGlyphWidth(&u8g2.u8g2, enc);
  int xoff = u8g2.u8g2.glyph_x_offset;
  return xoff > 0 ? xoff : 0;
}

// Width of one rendered word — measures the bold prefix in the Bold face
// and the tail in the Body face, plus kBionicRestGapPx between them.
// Falls back to a single Body measurement if the word doesn't qualify.
static int measureBionicWord(const char *word, int len) {
  if (len <= 0)
    return 0;
  int strong = bionicPrefixBytes(word, len);
  if (strong <= 0) {
    useBody();
    return measureSlice(word, len);
  }
  useBold();
  int wStrong = measureSlice(word, strong);
  useBody();
  int wTail = measureSlice(word + strong, len - strong);
  return wStrong + kBionicRestGapPx + wTail;
}

static constexpr size_t kPlainLineMax = 320;

// Markdown books arrive with control bytes (md_style.h). When markdown
// styling is off for them (bionic / OpenDyslexic), drop the bytes so the
// plain and bionic paths see ordinary text. Returns `line` or `buf`.
static const char *plainMarkdownLine(const char *line, char *buf) {
  if (!s_markdown)
    return line;
  size_t n = strlen(line);
  if (n >= kPlainLineMax)
    n = kPlainLineMax - 1;
  n = mdStripControls(line, n, buf);
  buf[n] = 0;
  return buf;
}

// Filled dot standing in for a `+` / `-` / `*` list bullet, centred on the
// x-height. Returns its width.
static int drawMdBullet(int x, int baseline, bool draw) {
  const int asc = bodyLayout().ascent;
  int d = (asc + 1) / 3;
  if (d < 3)
    d = 3;
  if (draw) {
    const int top = baseline - (asc * 36 + 50) / 100 - d / 2;
    const uint16_t color = u8g2.u8g2.font_decode.fg_color;
    for (int dy = 0; dy < d; dy++) {
      for (int dx = 0; dx < d; dx++) {
        const int ex = 2 * dx + 1 - d, ey = 2 * dy + 1 - d;
        if (ex * ex + ey * ey <= d * d + d)
          u8g2.u8g2.gfx->drawPixel(x + dx, top + dy, color);
      }
    }
  }
  return d;
}

// Lay out one resolved markdown line from `x`, drawing it when `draw`.
// Quote and list levels indent the text; a list label (the run before
// kMdListItem) hangs right-aligned in front of its item's column. Returns
// the width from `x`.
static int layoutMdLine(int x, int y, const char *line, MdStyleState *st, bool draw) {
  static constexpr int kMaxIndentLevels = 4;
  bodyLayout();
  auto column = [&](int level) {
    if (level > kMaxIndentLevels)
      level = kMaxIndentLevels;
    return x + level * s_mdIndentStep;
  };
  const int left = column(st->indent);
  int cursor = left;
  char prev = 0; // last byte placed on this line
  forEachMdStyleRun(
      line,
      [&](const char *seg, int segLen, bool bold, bool italic) {
        if (segLen <= 0)
          return;
        if (cursor < column(st->indent))
          cursor = column(st->indent);
        useMdFace(bold, italic, seg, segLen);
        if (seg[segLen] == kMdListItem) {
          const bool bullet = segLen == 1 && (seg[0] == '+' || seg[0] == '-' || seg[0] == '*');
          const int w = bullet ? drawMdBullet(0, y, false) : measureSlice(seg, segLen);
          int at = column(st->indent + 1) - s_mdLabelGap - w;
          if (at < cursor)
            at = cursor;
          if (draw && bullet)
            drawMdBullet(at, y, true);
          else if (draw)
            printSlice(at, y, seg, segLen);
          cursor = at + w + s_mdLabelGap;
          prev = 0;
          return;
        }
        if (draw) {
          // Oblique glyphs sit +xoff of the cursor. After a space, pull the
          // run left so the gap matches roman text; the advance is
          // unchanged. Only after a space: after a quote or bracket
          // (`'*They*'`) the shift would land on top of it.
          int drawX = cursor;
          if (italic && prev == ' ') {
            drawX -= firstGlyphXOff(seg, segLen);
            if (drawX < left)
              drawX = left;
          }
          printSlice(drawX, y, seg, segLen);
        }
        cursor += measureSlice(seg, segLen);
        prev = seg[segLen - 1];
      },
      st);
  useBody();
  return cursor - x;
}

static int measureBionic(const char *line) {
  int total = 0;
  forEachLineSegment(line, [&](const char *seg, int segLen, bool isWord) {
    if (!isWord) {
      useBody();
      total += measureSlice(seg, segLen);
      return;
    }
    total += measureBionicWord(seg, segLen);
  });
  useBody();
  return total;
}

static void drawBionic(int x, int y, const char *line) {
  int cursorX = x;
  forEachLineSegment(line, [&](const char *seg, int segLen, bool isWord) {
    if (segLen <= 0)
      return;
    if (!isWord) {
      useBody();
      printSlice(cursorX, y, seg, segLen);
      cursorX += measureSlice(seg, segLen);
      return;
    }
    int strong = bionicPrefixBytes(seg, segLen);
    if (strong <= 0) {
      useBody();
      printSlice(cursorX, y, seg, segLen);
      cursorX += measureSlice(seg, segLen);
      return;
    }
    useBold();
    printSlice(cursorX, y, seg, strong);
    cursorX += measureSlice(seg, strong);
    cursorX += kBionicRestGapPx;
    useBody();
    printSlice(cursorX, y, seg + strong, segLen - strong);
    cursorX += measureSlice(seg + strong, segLen - strong);
  });
  useBody();
}

int measureStyledLine(const char *line, MdStyleState *ioStyle) {
  if (!line)
    return 0;
  if (markdownStyleActive()) {
    MdStyleState local;
    return layoutMdLine(0, 0, line, ioStyle ? ioStyle : &local, false);
  }
  char plain[kPlainLineMax];
  line = plainMarkdownLine(line, plain);
  if (s_bionic)
    return measureBionic(line);
  useBody();
  return renderText(u8g2, line, strlen(line));
}

void drawStyledLine(int x, int y, const char *line, MdStyleState *ioStyle) {
  if (!line)
    return;
  if (markdownStyleActive()) {
    MdStyleState local;
    layoutMdLine(x, y, line, ioStyle ? ioStyle : &local, true);
    return;
  }
  char plain[kPlainLineMax];
  line = plainMarkdownLine(line, plain);
  if (s_bionic) {
    drawBionic(x, y, line);
    return;
  }
  useBody();
  renderText(u8g2, line, strlen(line), x, y, true);
}

int measureBionicLine(const char *line) { return measureStyledLine(line, nullptr); }
void drawBionicLine(int x, int y, const char *line) { drawStyledLine(x, y, line, nullptr); }

void invalidateLayoutCache() { s_layoutValid = false; }

} // namespace Font
