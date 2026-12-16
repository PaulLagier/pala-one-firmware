#include "word_cursor.h"

#include "text_util.h"

static bool isWordSpace(int c) { return c == '\r' || isBreakableWhitespaceByte(char(c)); }

uint32_t readWordAt(IReadStream &stream, uint32_t pos, uint32_t limit, char *buf, size_t cap,
                    uint32_t *end) {
  size_t len = 0;
  uint32_t start = limit;
  if (cap)
    buf[0] = '\0';
  if (pos < limit && stream.seek(pos)) {
    for (; pos < limit; ++pos) {
      const int c = stream.read();
      if (c < 0)
        break;
      if (isWordSpace(c)) {
        if (start != limit)
          break;
        continue;
      }
      if (start == limit)
        start = pos;
      if (len + 1 < cap)
        buf[len++] = char(c);
    }
  }
  // Drop a multibyte sequence cut short by the buffer.
  size_t lead = len;
  while (lead > 0 && isUtf8ContinuationByte(uint8_t(buf[lead - 1])))
    --lead;
  if (lead > 0 && lead + size_t(utf8CharLenFromLead(uint8_t(buf[lead - 1]))) - 1 > len)
    len = lead - 1;
  if (cap)
    buf[len] = '\0';
  if (end)
    *end = start == limit ? limit : pos;
  return start;
}

uint32_t prevWordStart(IReadStream &stream, uint32_t from, uint32_t cur) {
  uint32_t last = cur;
  bool prevSpace = true;
  if (from < cur && stream.seek(from)) {
    for (uint32_t pos = from; pos < cur; ++pos) {
      const int c = stream.read();
      if (c < 0)
        break;
      const bool space = isWordSpace(c);
      if (prevSpace && !space)
        last = pos;
      prevSpace = space;
    }
  }
  return last;
}
