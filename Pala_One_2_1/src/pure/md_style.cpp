#include "md_style.h"

// Paragraph resolver — see md_style.h for the rules. Emphasis follows the
// CommonMark "process emphasis" procedure for `*` only (no `_`), without
// the openers_bottom shortcut: units are small, so O(n^2) is fine.

namespace {

// Decode the code point starting at `i` (malformed bytes decode as
// themselves). `i >= len` is the end of the unit: 0, which counts as
// whitespace for flanking.
uint32_t cpAt(const char* b, size_t len, size_t i) {
  if (i >= len) return 0;
  uint8_t c = (uint8_t)b[i];
  int extra = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2
            : (c & 0xF8) == 0xF0 ? 3 : 0;
  if (extra == 0) return c;
  if (i + (size_t)extra >= len) return c;
  uint32_t cp = c & (0x3Fu >> extra);
  for (int k = 1; k <= extra; k++) {
    uint8_t cc = (uint8_t)b[i + (size_t)k];
    if ((cc & 0xC0) != 0x80) return c;
    cp = (cp << 6) | (cc & 0x3F);
  }
  return cp;
}

// Code point ending just before `i`; 0 at the start of the unit.
uint32_t cpBefore(const char* b, size_t len, size_t i) {
  if (i == 0) return 0;
  size_t s = i - 1;
  int back = 0;
  while (s > 0 && back < 3 && ((uint8_t)b[s] & 0xC0) == 0x80) {
    s--;
    back++;
  }
  return cpAt(b, len, s);
}

bool isAsciiPunct(uint32_t c) {
  return (c >= 0x21 && c <= 0x2F) || (c >= 0x3A && c <= 0x40) ||
         (c >= 0x5B && c <= 0x60) || (c >= 0x7B && c <= 0x7E);
}

// Unicode whitespace (plus our control bytes and the unit edges).
bool isWs(uint32_t c) {
  return c == 0 || c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
         c == '\f' || c == '\v' || c == 0xA0 || c == 0x1680 ||
         (c >= 0x2000 && c <= 0x200A) || c == 0x202F || c == 0x205F ||
         c == 0x3000 || (c >= (uint32_t)kMdBoldOn && c <= (uint32_t)kMdHeading);
}

// Unicode punctuation and symbols that books actually contain: ASCII,
// Latin-1 punctuation (¡ « » ¿ …), ×/÷, general punctuation (‘ ’ “ ” – —
// …), currency, CJK brackets.
bool isPunct(uint32_t c) {
  if (c < 0x80) return isAsciiPunct(c);
  if (c >= 0xA1 && c <= 0xBF) {
    return c != 0xAA && c != 0xB2 && c != 0xB3 && c != 0xB5 && c != 0xB9 &&
           c != 0xBA && c != 0xBC && c != 0xBD && c != 0xBE;
  }
  return c == 0xD7 || c == 0xF7 || (c >= 0x2010 && c <= 0x2027) ||
         (c >= 0x2030 && c <= 0x205E) || (c >= 0x20A0 && c <= 0x20CF) ||
         (c >= 0x3001 && c <= 0x3003) || (c >= 0x3008 && c <= 0x3011);
}

// `#`..`######` + space (or end) at `i`. Marks the prefix and any closing
// `#` sequence; returns the index of the first content byte.
size_t resolveHeading(char* buf, size_t len, size_t i) {
  size_t h = i;
  while (h < len && buf[h] == '#' && h - i < 6) h++;
  if (h == i || (h < len && buf[h] != ' ' && buf[h] != '\t')) return i;
  buf[i] = kMdHeading;
  for (size_t k = i + 1; k < h; k++) buf[k] = kMdHidden;
  size_t p = h;
  while (p < len && (buf[p] == ' ' || buf[p] == '\t')) buf[p++] = kMdHidden;

  // Optional closing sequence: ` ##` before trailing spaces.
  size_t e = len;
  while (e > p && (buf[e - 1] == ' ' || buf[e - 1] == '\t')) e--;
  size_t c = e;
  while (c > p && buf[c - 1] == '#') c--;
  if (c < e && (c == p || buf[c - 1] == ' ' || buf[c - 1] == '\t')) {
    while (c > p && (buf[c - 1] == ' ' || buf[c - 1] == '\t')) c--;
    for (size_t k = c; k < e; k++) buf[k] = kMdHidden;
  }
  return p;
}

// `* * *` / `- - -` / `***`: three or more of one marker and nothing else.
bool isThematicBreak(const char* buf, size_t len, size_t i) {
  const char m = buf[i];
  if (m != '*' && m != '-') return false;
  int n = 0;
  for (; i < len; i++) {
    if (buf[i] == m) n++;
    else if (buf[i] != ' ' && buf[i] != '\t') return false;
  }
  return n >= 3;
}

// List marker at `i`, after up to 8 spaces of nesting (2 per level):
// `+ `, `- `, `* ` or 1-9 digits + `.`/`)` + space. Marks the nesting and
// the marker's space; returns the index of the first content byte.
size_t resolveListMarker(char* buf, size_t len, size_t i) {
  size_t m = i;
  while (m < len && buf[m] == ' ' && m - i < 8) m++;
  size_t sp = m;  // the space that ends the marker
  if (m < len && (buf[m] == '+' || buf[m] == '-' || buf[m] == '*')) {
    if (isThematicBreak(buf, len, m)) return i;
    sp = m + 1;
  } else {
    while (sp < len && buf[sp] >= '0' && buf[sp] <= '9' && sp - m < 9) sp++;
    if (sp == m || sp >= len || (buf[sp] != '.' && buf[sp] != ')')) return i;
    sp++;
  }
  if (sp >= len || buf[sp] != ' ') return i;

  for (size_t k = i; k < m; k++) {
    buf[k] = ((k - i) % 2 == 0 && k + 1 < m) ? kMdIndent : kMdHidden;
  }
  buf[sp] = kMdListItem;
  return sp + 1;
}

void markOpener(char* buf, const MdDelim& d, int use) {
  const size_t at = d.start + d.len - (size_t)use;
  if (use == 2) {
    buf[at] = kMdBoldOn;
    buf[at + 1] = kMdHidden;
  } else {
    buf[at] = kMdItalicOn;
  }
}

void markCloser(char* buf, const MdDelim& d, int use) {
  if (use == 2) {
    buf[d.start] = kMdBoldOff;
    buf[d.start + 1] = kMdHidden;
  } else {
    buf[d.start] = kMdItalicOff;
  }
}

void processEmphasis(char* buf, MdDelim* d, size_t n) {
  for (size_t c = 0; c < n; c++) {
    if (!d[c].active || !d[c].canClose) continue;
    while (d[c].len > 0) {
      size_t o = n;
      for (size_t k = c; k-- > 0;) {
        const MdDelim& op = d[k];
        if (!op.active || op.len == 0 || !op.canOpen) continue;
        // Rule of 3: `*a**b*` must not pair the inner `**` with a `*`.
        const bool bothSides = op.canClose || d[c].canOpen;
        const unsigned sum = (unsigned)op.origLen + d[c].origLen;
        if (bothSides && sum % 3 == 0 &&
            !(op.origLen % 3 == 0 && d[c].origLen % 3 == 0)) {
          continue;
        }
        o = k;
        break;
      }
      if (o == n) break;
      const int use = (d[o].len >= 2 && d[c].len >= 2) ? 2 : 1;
      markOpener(buf, d[o], use);
      markCloser(buf, d[c], use);
      d[o].len = (uint16_t)(d[o].len - use);
      d[c].start = (uint16_t)(d[c].start + use);
      d[c].len = (uint16_t)(d[c].len - use);
      // Delimiters between a matched pair can no longer match.
      for (size_t k = o + 1; k < c; k++) d[k].active = false;
    }
    if (d[c].len > 0 && !d[c].canOpen) d[c].active = false;
  }
}

}  // namespace

void mdResolveUnit(char* buf, size_t len, bool paragraphStart,
                   MdDelim* scratch, size_t scratchCap) {
  if (!buf || len == 0) return;
  if (len > 0xFFFF) len = 0xFFFF;  // MdDelim offsets are 16-bit

  for (size_t i = 0; i < len; i++) {
    if (mdIsControl(buf[i])) buf[i] = kMdHidden;
  }

  size_t i = 0;
  if (paragraphStart) {
    // `>` quote markers, possibly nested (`> > text`).
    while (i < len && buf[i] == '>') {
      buf[i++] = kMdIndent;
      if (i < len && buf[i] == ' ') buf[i++] = kMdHidden;
    }
    i = resolveListMarker(buf, len, i);
    i = resolveHeading(buf, len, i);
  }

  size_t nd = 0;
  size_t brackets[16];
  size_t nb = 0;
  // Link syntax is hidden after the scan so flanking still sees the real
  // `[` / `)` next to a delimiter (`**[site](url)**`).
  struct LinkSpan { size_t open, close, end; };
  LinkSpan links[16];
  size_t nl = 0;
  size_t escaped = len;  // byte kept literal by the latest `\`
  while (i < len) {
    const char c = buf[i];
    if (c == '\\' && i + 1 < len && isAsciiPunct((uint8_t)buf[i + 1])) {
      buf[i] = kMdHidden;
      escaped = i + 1;
      i += 2;  // escaped byte stays literal and is never a delimiter
      continue;
    }
    if (c == '`') {
      // Code span: closes at the next run of the same length.
      size_t e = i;
      while (e < len && buf[e] == '`') e++;
      const size_t n = e - i;
      size_t j = e;
      while (j < len) {
        size_t k = j;
        while (k < len && buf[k] == '`') k++;
        if (k - j == n) break;
        j = (k > j) ? k : j + 1;
      }
      if (j >= len) {
        i = e;  // unmatched run stays literal
        continue;
      }
      for (size_t k = i; k < e; k++) buf[k] = kMdHidden;
      for (size_t k = j; k < j + n; k++) buf[k] = kMdHidden;
      i = j + n;
      continue;
    }
    if (c == '*') {
      size_t e = i;
      while (e < len && buf[e] == '*') e++;
      if (scratch && nd < scratchCap) {
        const uint32_t prev = cpBefore(buf, len, i);
        const uint32_t next = cpAt(buf, len, e);
        const bool left = !isWs(next) && (!isPunct(next) || isWs(prev) || isPunct(prev));
        const bool right = !isWs(prev) && (!isPunct(prev) || isWs(next) || isPunct(next));
        const uint16_t runLen = (uint16_t)(e - i);
        scratch[nd++] = MdDelim{(uint16_t)i, runLen, runLen, left, right, true};
      }
      i = e;
      continue;
    }
    if (c == '[') {
      // An image `![alt](url)` opens at its `!`.
      const bool image = i > 0 && buf[i - 1] == '!' && escaped != i - 1;
      if (nb < sizeof(brackets) / sizeof(brackets[0])) brackets[nb++] = image ? i - 1 : i;
      i++;
      continue;
    }
    if (c == ']' && nb > 0) {
      const size_t open = brackets[--nb];
      if (i + 1 < len && buf[i + 1] == '(') {
        size_t r = i + 2;
        while (r < len && buf[r] != ')' && buf[r] != ' ' && buf[r] != '\t') r++;
        // Optional title: `(url "title")` or `(url 'title')`.
        size_t q = r;
        while (q < len && buf[q] == ' ') q++;
        if (q > r && q < len && (buf[q] == '"' || buf[q] == '\'')) {
          size_t t = q + 1;
          while (t < len && buf[t] != buf[q]) t++;
          if (t < len) {
            r = t + 1;
            while (r < len && buf[r] == ' ') r++;
          }
        }
        if (r < len && buf[r] == ')' && nl < sizeof(links) / sizeof(links[0])) {
          links[nl++] = LinkSpan{open, i, r};
          i = r + 1;
          continue;
        }
      }
      i++;
      continue;
    }
    i++;
  }

  for (size_t k = 0; k < nl; k++) {
    const size_t open = links[k].open;
    if (buf[open] == '!') buf[open + 1] = kMdHidden;
    buf[open] = kMdHidden;
    for (size_t b = links[k].close; b <= links[k].end; b++) buf[b] = kMdHidden;
  }

  if (!scratch || nd == 0) return;
  processEmphasis(buf, scratch, nd);

  // Leftovers: hide markers glued to a word, keep free-standing ones.
  for (size_t k = 0; k < nd; k++) {
    const MdDelim& d = scratch[k];
    if (d.len == 0 || !(d.canOpen || d.canClose)) continue;
    for (size_t b = d.start; b < (size_t)d.start + d.len; b++) buf[b] = kMdHidden;
  }
}
