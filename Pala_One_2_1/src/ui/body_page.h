#pragma once
#include "src/ui/font.h"
#include "src/pure/md_style.h"
#include "src/pure/page_text_buffer.h"

// Markdown pagination state for one page. `stream` must serve resolved bytes
// (MdReadStream) and `start` is the style in effect at the page's first byte.
// `lineStyles`, when set, receives the style at the start of each line that
// prepareBodyPage appends to its buffer (PageTextBuffer::maxLines entries).
struct BodyPageMarkdown {
  MdStyleState start;
  MdStyleState *lineStyles = nullptr;
};

// Paginate one body page. Markdown carries bold/italic across soft-wrapped
// lines and resets on source newlines; `carry` is the style at the start of
// the line being measured or emitted.
inline uint32_t paginateBodyPage(IReadStream &stream, uint32_t start, const LayoutMetrics &metrics,
                                 const BodyPageMarkdown *markdown, MdStyleState &carry,
                                 const LineCallback &onLine) {
  if (!markdown)
    return paginatePage(stream, start, metrics, Font::measureBionicLine, onLine);
  carry = markdown->start;
  return paginatePage(
      stream, start, metrics,
      [&](const char *s) {
        MdStyleState st = carry;
        return Font::measureStyledLine(s, &st);
      },
      onLine, [&](const char *line, size_t length) { mdAdvanceStyle(line, length, &carry); },
      [&]() { carry = MdStyleState{}; });
}

// Use compact ordinary-line bounds; grow only for glyphs on this page. Bounds
// grow monotonically within the bundled font BBX, so the fixed point is finite.
// Drawing, extraction and offset scans must all use this same geometry.
inline uint32_t prepareBodyPage(IReadStream &stream, uint32_t start, LayoutMetrics &metrics,
                                PageTextBuffer *buffer = nullptr,
                                const BodyPageMarkdown *markdown = nullptr) {
  metrics = Font::bodyLayout();
  MdStyleState carry;
  for (;;) {
    const LayoutMetrics candidate = metrics;
    if (buffer)
      buffer->clear();
    const uint32_t next =
        paginateBodyPage(stream, start, candidate, markdown, carry,
                         [&](const char *line, size_t length) {
                           Font::includeTextBounds(metrics, line, length);
                           if (!buffer)
                             return;
                           const size_t index = buffer->count;
                           buffer->append(line, length);
                           if (markdown && markdown->lineStyles && buffer->valid)
                             markdown->lineStyles[index] = carry;
                         });
    if (metrics.ascent == candidate.ascent && metrics.descent == candidate.descent)
      return next;
    Font::completePageLayout(metrics);
  }
}
