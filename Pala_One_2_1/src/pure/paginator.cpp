#include "paginator.h"

#include <string.h>

#include "text_util.h"
#include "utf8_clusters.h"

// Fixed scratch buffers for the paginator's working state. Sized for
// "any line that could possibly fit on the display" + "any reasonable
// word/URL length" with margin. Stays on the call stack — no heap.
static constexpr size_t kLineMax = 256;
static constexpr size_t kTokenMax = 512;
static constexpr size_t kScratchMax = kLineMax + kTokenMax + 1;

uint32_t paginatePage(IReadStream &in, uint32_t startPos, const LayoutMetrics &m,
                      const MeasureFn &measure, const LineCallback &onLine,
                      const SoftWrapCommitFn &onSoftWrapCommit, const StyleResetFn &onStyleReset) {
  if (!in.seek(startPos))
    return startPos;

  // Vertical layout is tracked in PIXELS (usedH), not whole-line counts, so a
  // blank line between paragraphs can consume a fractional gap (e.g. a
  // half-height paragraph break) instead of a full empty line. budgetH is the
  // usable text height; a full text line costs m.lineH, a paragraph gap costs
  // gapH. The page-fill test (pageFull) is identical in the draw and measure
  // passes (both advance usedH the same way), so page offsets stay
  // deterministic for back-nav and the on-disk offset cache.
  const int budgetH = m.maxLines * m.lineH;
  const int gapH = (m.paragraphGapH > 0) ? m.paragraphGapH : m.lineH;
  int usedH = 0;
  // This holds the content that has been incorporated into the current line.
  char line[kLineMax];
  // Indicates how many characters of line are part of the current line.
  size_t lineLen = 0;
  // This indicates the current calculated width of everything
  // already added to the current line. Unused when onSoftWrapCommit is set
  // (full-line measure).
  int lineW = 0;
  // In order to avoid recomputing the width of the whole line
  // every time we only recalculate based on the previously
  // added tokens up to the last whitespace which we refer to as the tail.
  // tailStart indicates where in the current line the tail beings.
  size_t tailStart = 0;
  // tailW indicates how wide the tail was at the time it was
  // incorporated into the line. lineW already includes tailW
  // which is why you'll see a lot of lineW - tailW in the token
  // addition calculations.
  int tailW = 0;
  int spaceW = -1;
  // This holds the accumulated token that should next be added to the current line.
  char token[kTokenMax] = {};
  size_t tokLen = 0;
  // This is a scratch pad used to recalculate the length of the tail when the
  // latest token is added to it to see if the new token will push the line over
  // the line limit (or the full candidate line, for markdown).
  char scratch[kScratchMax];

  uint32_t lineStartPos = startPos;
  uint32_t tokenStartPos = startPos;

  auto trimTrailing = [](const char *buf, size_t &len) {
    while (len > 0 && buf[len - 1] == ' ')
      len--;
  };

  auto trimLeading = [](char *buf, size_t &len) {
    size_t i = 0;
    while (i < len && buf[i] == ' ')
      i++;
    if (i > 0) {
      memmove(buf, buf + i, len - i);
      len -= i;
    }
  };

  auto emit = [&](const char *buf, size_t len) {
    usedH += m.lineH;
    if (onLine)
      onLine(buf, len);
  };

  // True once there's no room left for another full text line calculated
  // according to pixel budgets.
  auto pageFull = [&]() -> bool { return usedH + m.lineH > budgetH; };

  // softWrap=true: width/token split, so markdown style carries into the next
  // visual line. softWrap=false: source newline or end flush, so style resets.
  auto flushLine = [&](bool softWrap) {
    trimTrailing(line, lineLen);
    line[lineLen] = 0;
    emit(line, lineLen);
    if (softWrap) {
      if (onSoftWrapCommit)
        onSoftWrapCommit(line, lineLen);
    } else if (onStyleReset) {
      onStyleReset();
    }
    lineLen = 0;
    lineW = 0;
    tailStart = 0;
    tailW = 0;
  };

  auto safeReturn = [&](uint32_t off) -> uint32_t {
    if (off <= startPos)
      off = startPos + 1;
    size_t sz = in.size();
    if (sz > 0 && off > sz)
      off = (uint32_t)sz;
    return off;
  };

  auto lineEndsWithSpace = [&]() -> bool { return lineLen > 0 && line[lineLen - 1] == ' '; };

  // Hard-break the token buffer: emit prefix-by-prefix lines, each as wide
  // as fits at the current font, until the token is consumed. Updates
  // `tokenStartPos` as bytes leave so safeReturn can compute the correct
  // resume offset on early-out.
  auto hardBreakToken = [&]() -> uint32_t {
    while (tokLen > 0) {
      size_t fitLen = 0;
      while (fitLen < tokLen) {
        int clen = int(PalaUtf8::clusterBytes(token, tokLen, fitLen));
        if (clen <= 0)
          break;
        if (fitLen + (size_t)clen > tokLen || fitLen + (size_t)clen >= kLineMax)
          break;
        char saved = token[fitLen + clen];
        token[fitLen + clen] = 0;
        bool fits = measure(token) <= m.maxWidth;
        token[fitLen + clen] = saved;
        if (!fits)
          break;
        fitLen += (size_t)clen;
      }
      if (fitLen == 0) {
        int clen = int(PalaUtf8::clusterBytes(token, tokLen, 0));
        if (clen <= 0)
          clen = 1;
        if ((size_t)clen > tokLen)
          clen = (int)tokLen;
        fitLen = (size_t)clen;
      }

      char saved = token[fitLen];
      token[fitLen] = 0;
      emit(token, fitLen);
      if (onSoftWrapCommit)
        onSoftWrapCommit(token, fitLen);
      token[fitLen] = saved;

      if (pageFull())
        return safeReturn(tokenStartPos + (uint32_t)fitLen);

      memmove(token, token + fitLen, tokLen - fitLen);
      tokLen -= fitLen;
      tokenStartPos += (uint32_t)fitLen;
    }
    return 0;
  };

  // Start a fresh line with the token, hard-breaking it if it can't fit on
  // a line by itself. tokenW is the computed width of the token being used.
  auto startLineWithToken = [&](int tokenW) -> uint32_t {
    if (tokenW > m.maxWidth || tokLen >= kLineMax) {
      return hardBreakToken();
    }
    memcpy(line, token, tokLen);
    lineLen = tokLen;
    lineW = tailW = tokenW;
    tailStart = 0;
    lineStartPos = tokenStartPos;
    tokLen = 0;
    return 0;
  };

  // Try to append the current token to the line. Flushes the line first if
  // the combined width would overflow; falls into hardBreakToken if even a
  // standalone token won't fit. Clears `tokLen` on success.
  auto appendTokenToLine = [&]() -> uint32_t {
    if (tokLen == 0)
      return 0;

    trimLeading(token, tokLen);
    if (tokLen == 0)
      return 0;
    token[tokLen] = 0;

    if (lineLen == 0) {
      return startLineWithToken(measure(token));
    }
    int candidateW;
    int combinedW = 0;
    if (onSoftWrapCommit) {
      // Markdown: a prefix `**` can change this token's face, so measure the
      // whole candidate line.
      memcpy(scratch, line, lineLen);
      memcpy(scratch + lineLen, token, tokLen);
      scratch[lineLen + tokLen] = 0;
      candidateW = measure(scratch);
    } else {
      // Only put the tail and the token into scratch to recompute width
      // since the new token isn't going to be able to influence the layout
      // of anything before that.
      const size_t tailLen = lineLen - tailStart;
      memcpy(scratch, line + tailStart, tailLen);
      memcpy(scratch + tailLen, token, tokLen);
      scratch[tailLen + tokLen] = 0;
      combinedW = measure(scratch);
      // lineW includes the width of the tail without the new token, so we
      // need to subtract that here before adding the width of tail + token.
      candidateW = lineW - tailW + combinedW;
    }

    if (candidateW > m.maxWidth || lineLen + tokLen >= kLineMax) {
      flushLine(/*softWrap=*/true);
      if (pageFull())
        return safeReturn(tokenStartPos);
      return startLineWithToken(measure(token));
    }

    // The token fits entirely, perhaps having modified the tail
    // width. Regardless, candidateW is the new width of the line.
    // The tail only moves forward on whitespace so for the moment
    // the start remains the same and the width becomes combinedW.
    memcpy(line + lineLen, token, tokLen);
    lineLen += tokLen;
    if (!onSoftWrapCommit) {
      lineW = candidateW;
      tailW = combinedW;
    }
    tokLen = 0;
    return 0;
  };

  while (in.available() && !pageFull()) {
    uint32_t charPos = in.position();
    int rb = in.read();
    if (rb < 0)
      break;
    char c = (char)rb;
    if (c == '\r')
      continue;

    if (c == '\n') {
      uint32_t forcedNext = appendTokenToLine();
      if (forcedNext != 0)
        return forcedNext;
      // Empty line = paragraph break. Height can be full or half line depending on settings.
      if (lineLen == 0) {
        // If we're at the top of the page, just skip it.
        if (usedH > 0) {
          usedH += gapH;
          if (onLine)
            onLine("", 0);
        }
        // Reset even at the top of the page: a source newline always ends
        // the paragraph's style.
        if (onStyleReset)
          onStyleReset();
      } else {
        flushLine(/*softWrap=*/false);
      }
      if (pageFull())
        return safeReturn(in.position());
      lineStartPos = in.position();
      continue;
    }

    if (isBreakableWhitespaceByte(c)) {
      uint32_t forcedNext = appendTokenToLine();
      if (forcedNext != 0)
        return forcedNext;
      if (lineLen > 0 && !lineEndsWithSpace() && lineLen < kLineMax - 1) {
        if (!onSoftWrapCommit) {
          // Same telescoping method as a token append: the trailing space's
          // marginal width is measure(tail + " ") - measure(tail), in case the
          // space modifies the tail's width. The space then starts a fresh
          // one-byte trailing chunk.
          if (spaceW < 0)
            spaceW = measure(" ");
          const size_t tailLen = lineLen - tailStart;
          memcpy(scratch, line + tailStart, tailLen);
          scratch[tailLen] = ' ';
          scratch[tailLen + 1] = 0;
          lineW += measure(scratch) - tailW;
        }
        line[lineLen++] = ' ';
        if (!onSoftWrapCommit) {
          tailStart = lineLen - 1;
          tailW = spaceW;
        }
      }
      continue;
    }

    // Defensive: if the token buffer is full (degenerate input — a long
    // run of non-breakable bytes), force a flush before appending. Normal
    // text never reaches this branch.
    if (tokLen >= kTokenMax - 1 || (tokLen >= kTokenMax - 4 && ((uint8_t)c & 0xC0) != 0x80)) {
      // Keep the final complete cluster in place until the next codepoint
      // arrives: it may be a combining accent attached to that base. The
      // flush only writes below heldStart, so no extra scratch array is needed.
      size_t heldStart = 0;
      for (size_t i = 0; i < tokLen;) {
        heldStart = i;
        i += PalaUtf8::clusterBytes(token, tokLen, i);
      }
      if (heldStart > 0) {
        const size_t heldLen = tokLen - heldStart;
        const uint32_t heldPos = tokenStartPos + uint32_t(heldStart);
        const char firstHeld = token[heldStart];
        tokLen = heldStart;
        uint32_t forcedNext = appendTokenToLine();
        if (forcedNext != 0)
          return forcedNext;
        token[heldStart] = firstHeld;
        memmove(token, token + heldStart, heldLen);
        tokLen = heldLen;
        tokenStartPos = heldPos;
      } else {
        // Degenerate input consisting of one oversized combining cluster.
        uint32_t forcedNext = appendTokenToLine();
        if (forcedNext != 0)
          return forcedNext;
      }
    }
    if (tokLen == 0)
      tokenStartPos = charPos;
    token[tokLen++] = c;

    if (isBreakablePunctuationByte(c)) {
      uint32_t forcedNext = appendTokenToLine();
      if (forcedNext != 0)
        return forcedNext;
    }
  }

  uint32_t forcedNext = appendTokenToLine();
  if (forcedNext != 0)
    return forcedNext;

  if (!pageFull() && lineLen > 0) {
    flushLine(/*softWrap=*/false);
  }

  return safeReturn(in.position());
}
