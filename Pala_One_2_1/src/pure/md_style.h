#ifndef PALA_PURE_MD_STYLE_H
#define PALA_PURE_MD_STYLE_H

// Markdown body-text styling in two stages.
//
// 1. mdResolveUnit (md_style.cpp) resolves one paragraph (source line) at a
//    time, in place and 1:1 byte for byte, so file offsets never move:
//      - `*` emphasis per CommonMark (delimiter runs, flanking, rule of 3):
//        matched markers become kMdBoldOn/Off / kMdItalicOn/Off.
//      - Unmatched markers that touch a word (`**she said`) become
//        kMdHidden; free-standing ones (`* * *`, `2 * 3`) stay literal `*`.
//      - `\` before ASCII punctuation is hidden, the next byte stays literal.
//      - Paragraph start: each `>` quote marker -> kMdIndent; a list marker
//        (`+ `, `- `, `* `, `1. `, `1) `, two leading spaces per nesting
//        level) -> its separating space becomes kMdListItem; ATX heading
//        `#`..`######` + space -> first `#` kMdHeading, rest hidden.
//      - `[text](url "title")` keeps `text`, hides the rest; an image
//        `![alt](url)` also hides the `!`.
//      - Code spans: the backtick runs are hidden, the content stays literal.
//    MdReadStream (md_stream.h) applies this to a whole book lazily.
//
// 2. forEachMdStyleRun walks resolved text: control bytes adjust the style
//    and are never emitted; everything else comes out in styled runs.
//    Style is a pair of depth counters, a heading flag and an indent
//    level, and every paragraph resolves to balanced markers, so the style
//    at a byte depends only on the bytes before it in its paragraph — not
//    on where lines or pages were cut.
//
// Pure — no Arduino / display deps — so host tests cover it.

#include "arduino_compat.h"

// Control bytes written by mdResolveUnit. Never valid in text: raw bytes in
// this range are rewritten to kMdHidden during resolution.
static constexpr char kMdBoldOn    = 0x01;
static constexpr char kMdBoldOff   = 0x02;
static constexpr char kMdItalicOn  = 0x03;
static constexpr char kMdItalicOff = 0x04;
static constexpr char kMdHidden    = 0x05;
static constexpr char kMdHeading   = 0x06;
// One indent level (quote marker, or a nesting level before a list marker).
static constexpr char kMdIndent    = 0x07;
// Ends a list label (`1.`, or the bullet `+`/`-`/`*`) and opens the item's
// indent level. Text after it, and the item's wrapped lines, start one
// level deeper; the label hangs in front of that column.
static constexpr char kMdListItem  = 0x08;

inline bool mdIsControl(char c) {
  return c >= kMdBoldOn && c <= kMdListItem;
}

struct MdStyleState {
  uint8_t bold = 0;    // open strong spans
  uint8_t italic = 0;  // open emphasis spans
  bool heading = false;
  uint8_t indent = 0;  // quote + list levels of the current paragraph

  bool isBold() const { return bold > 0 || heading; }
  bool isItalic() const { return italic > 0; }
};

inline void mdApplyControl(char c, MdStyleState& st) {
  switch (c) {
    case kMdBoldOn:    if (st.bold < 255) st.bold++; break;
    case kMdBoldOff:   if (st.bold > 0) st.bold--; break;
    case kMdItalicOn:  if (st.italic < 255) st.italic++; break;
    case kMdItalicOff: if (st.italic > 0) st.italic--; break;
    case kMdHeading:   st.heading = true; break;
    case kMdIndent:
    case kMdListItem:  if (st.indent < 255) st.indent++; break;
    default: break;
  }
}

// ---------------------------------------------------------------------------
//  Stage 1: resolver (md_style.cpp)
// ---------------------------------------------------------------------------

// One `*` delimiter run while resolving. Scratch owned by the caller.
struct MdDelim {
  uint16_t start;    // first unconsumed byte of the run
  uint16_t len;      // unconsumed bytes
  uint16_t origLen;  // run length before matching (rule of 3)
  bool canOpen;
  bool canClose;
  bool active;       // still on the delimiter stack
};

// Largest unit resolved in one piece. Longer paragraphs are cut into
// kMdUnitMax slices counted from the paragraph start (see md_stream.h).
static constexpr size_t kMdUnitMax = 4096;
// Runs beyond this in one unit stay unresolved (hidden or literal, as if
// unmatched). Real books peak around 40.
static constexpr size_t kMdMaxDelims = 256;

// Resolve `buf[0..len)` in place. `len` excludes the paragraph's `\n`.
// `paragraphStart` enables the line-start syntax (quotes, lists, headings).
void mdResolveUnit(char* buf, size_t len, bool paragraphStart,
                   MdDelim* scratch, size_t scratchCap);

// ---------------------------------------------------------------------------
//  Stage 2: run walker
// ---------------------------------------------------------------------------

// Walk `len` bytes of resolved `line`, emitting `onRun(ptr, len, bold,
// italic)` for each non-empty run between control bytes. If `io` is
// non-null, start from it and write the ending state back.
template <typename Fn>
inline void forEachMdStyleRun(const char* line, size_t len, Fn onRun,
                              MdStyleState* io = nullptr) {
  if (!line) return;
  MdStyleState local;
  MdStyleState* st = io ? io : &local;
  size_t runStart = 0;
  for (size_t i = 0; i < len; i++) {
    if (!mdIsControl(line[i])) continue;
    if (i > runStart) {
      onRun(line + runStart, (int)(i - runStart), st->isBold(), st->isItalic());
    }
    mdApplyControl(line[i], *st);
    runStart = i + 1;
  }
  if (len > runStart) {
    onRun(line + runStart, (int)(len - runStart), st->isBold(), st->isItalic());
  }
}

// NUL-terminated overload.
template <typename Fn>
inline void forEachMdStyleRun(const char* line, Fn onRun, MdStyleState* io = nullptr) {
  if (!line) return;
  size_t len = 0;
  while (line[len]) len++;
  forEachMdStyleRun(line, len, onRun, io);
}

// Advance style over resolved text without emitting runs.
inline void mdAdvanceStyle(const char* line, size_t len, MdStyleState* io) {
  if (!io || !line) return;
  for (size_t i = 0; i < len; i++) {
    if (mdIsControl(line[i])) mdApplyControl(line[i], *io);
  }
}

inline void mdAdvanceStyle(const char* line, MdStyleState* io) {
  if (!io || !line) return;
  for (; *line; line++) {
    if (mdIsControl(*line)) mdApplyControl(*line, *io);
  }
}

// Copy `src[0..len)` to `dst` as plain text: indent and list-item bytes
// become spaces (`+ item`, ` quote`), other control bytes are dropped.
// Returns bytes written. `dst` may equal `src`.
inline size_t mdStripControls(const char* src, size_t len, char* dst) {
  size_t o = 0;
  for (size_t i = 0; i < len; i++) {
    const char c = src[i];
    if (c == kMdIndent || c == kMdListItem) dst[o++] = ' ';
    else if (!mdIsControl(c)) dst[o++] = c;
  }
  return o;
}

#endif  // PALA_PURE_MD_STYLE_H
