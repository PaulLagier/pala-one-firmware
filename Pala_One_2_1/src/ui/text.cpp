#include "src/hal/cpu_burst.h"
#include "src/ui/text.h"
#include "src/ui/body_page.h"

#include "src/hal/display.h"          // u8g2
#include "src/pure/bookmarks_codec.h" // kOffsetUnset
#include "src/pure/md_stream.h"       // MdReadStream
#include "src/pure/paths.h"           // isMarkdownBookPath
#include "src/storage/page_cache.h"   // on-disk page-offset cache
#include "src/ui/font.h" // Font::useBody / bodyLayout / measureBionicLine / layoutForCache

#include <memory>
#include <new>

namespace {
// The stream a page is paginated from. Markdown books (Font::markdownEnabled)
// are read through MdReadStream, which serves the same offsets with markers
// resolved to control bytes; `markdown.start` is the style at the page start.
// Without memory for the wrapper the raw bytes are paginated instead.
struct BodySource {
  std::unique_ptr<MdReadStream> md;
  BodyPageMarkdown markdown;
  IReadStream *active;
  BodySource(IReadStream &raw, uint32_t start) : active(&raw) {
    if (!Font::markdownEnabled())
      return;
    md.reset(new (std::nothrow) MdReadStream(raw));
    if (md) {
      markdown.start = md->styleAt(start);
      active = md.get();
    }
  }
  IReadStream &stream() const { return *active; }
  const BodyPageMarkdown *style() const { return md ? &markdown : nullptr; }
};

// Sets the markdown flag from a book path for one lookup and restores it
// after: web handlers can run while a different book is open on-device.
struct MarkdownForPath {
  bool prev;
  explicit MarkdownForPath(const String &path) : prev(Font::markdownEnabled()) {
    Font::setMarkdownEnabled(isMarkdownBookPath(path));
  }
  ~MarkdownForPath() { Font::setMarkdownEnabled(prev); }
};
} // namespace

static uint32_t prepareBody(IReadStream &raw, uint32_t start, LayoutMetrics &metrics) {
  BodySource source(raw, start);
  return prepareBodyPage(source.stream(), start, metrics, nullptr, source.style());
}

// Main-thread staging avoids repeating an already validated page layout.
// Static storage keeps the bounded 4 KiB buffer off the Arduino task stack.
static PageTextBuffer s_pageText;
static IReadStream *s_preparedStream = nullptr;
static uint32_t s_preparedStart = 0, s_preparedNext = 0;
static size_t s_preparedSize = 0;
static LayoutMetrics s_preparedMetrics{};
static PageCacheLayout s_preparedLayout{};
static bool s_preparedMarkdown = false;
static bool s_preparedStyled = false;
static MdStyleState s_lineStyles[PageTextBuffer::maxLines];
static bool sameLayout(const PageCacheLayout &a, const PageCacheLayout &b) {
  return a.bodySize == b.bodySize && a.lineGap == b.lineGap && a.family == b.family &&
         a.bionic == b.bionic && a.halfGaps == b.halfGaps &&
         a.statusbarReserve == b.statusbarReserve && a.markdown == b.markdown;
}
void clearPagePrefetch() { s_preparedStream = nullptr; }
void prefetchPage(IReadStream &stream, uint32_t start) {
  const auto layout = Font::layoutForCache();
  if (s_preparedStream == &stream && s_preparedStart == start && s_preparedSize == stream.size() &&
      s_pageText.valid && sameLayout(layout, s_preparedLayout) &&
      s_preparedMarkdown == Font::markdownEnabled())
    return;
  clearPagePrefetch();
  if (start >= stream.size()) {
    s_pageText.clear();
    s_pageText.valid = false;
    s_preparedMetrics = Font::bodyLayout();
    s_preparedNext = start;
    return;
  }
  CpuBurst cpu;
  BodySource source(stream, start);
  source.markdown.lineStyles = s_lineStyles;
  s_preparedNext = prepareBodyPage(source.stream(), start, s_preparedMetrics, &s_pageText,
                                   source.style());
  s_preparedMarkdown = Font::markdownEnabled();
  s_preparedStyled = source.style() != nullptr;
  s_preparedStart = start;
  s_preparedSize = stream.size();
  s_preparedLayout = layout;
  if (s_pageText.valid)
    s_preparedStream = &stream;
}

// ============================================================================
//  Page primitives — one page at `startPos`, three flavors.
//
//  All set the body font before calling the paginator so the measure
//  function and the metrics describe the same face. Each returns the byte
//  offset where the next page begins.
// ============================================================================
uint32_t drawPageAt(File &f, uint32_t startPos) {
  BookReadStream stream(f);
  clearPagePrefetch();
  const auto next = drawPageAt(stream, startPos);
  clearPagePrefetch();
  return next;
}

uint32_t drawPageAt(IReadStream &stream, uint32_t startPos) {
  prefetchPage(stream, startPos);
  LayoutMetrics m = s_preparedMetrics;
  const uint32_t next = s_preparedNext;
  Font::useBody();

  int cursorY = TOP_PAD + m.ascent;
  auto onLine = [&](const char *buf, size_t len, MdStyleState *style) {
    // len 0 indicates a paragraph gap. Advance by gap height.
    if (len == 0) {
      cursorY += m.paragraphGapH;
      return;
    }
    // Drawing sets the active u8g2 font back to Body before returning, so
    // the next line measurement is consistent.
    Font::drawStyledLine(MARGIN_X, cursorY, buf, style);
    cursorY += m.lineH;
  };

  if (s_pageText.valid) {
    for (size_t i = 0; i < s_pageText.count; ++i) {
      const char *line = s_pageText.line(i);
      MdStyleState style = s_lineStyles[i];
      onLine(line, strlen(line), s_preparedStyled ? &style : nullptr);
    }
    return next;
  }
  // A pathological page must fall back to direct pagination, never truncation.
  BodySource source(stream, startPos);
  MdStyleState carry;
  return paginateBodyPage(source.stream(), startPos, m, source.style(), carry,
                          [&](const char *buf, size_t len) {
                            MdStyleState style = carry;
                            onLine(buf, len, source.style() ? &style : nullptr);
                          });
}

uint32_t extractPageText(File &f, uint32_t startPos, String &out) {
  MarkdownForPath markdown(String(f.path()));
  BookReadStream raw(f);
  BodySource source(raw, startPos);
  IReadStream &stream = source.stream();
  LayoutMetrics m;
  prepareBodyPage(stream, startPos, m, nullptr, source.style());
  Font::useBody();

  auto onLine = [&](const char *buf, size_t len) {
    // len 0 indicates paragraph break.
    if (len == 0) {
      out.concat("\n");
      return;
    }
    // Markdown lines carry control bytes; export plain text. Paginator lines
    // are shorter than its 256-byte line buffer, so `plain` fits.
    char plain[256];
    const size_t n = mdStripControls(buf, len < sizeof(plain) ? len : sizeof(plain), plain);
    // Trim leading whitespace (paginator already trims trailing).
    size_t start = 0;
    while (start < n && (plain[start] == ' ' || plain[start] == '\t'))
      start++;
    out.concat(plain + start, n - start);
    out.concat("\n");
  };

  MdStyleState carry;
  return paginateBodyPage(stream, startPos, m, source.style(), carry, onLine);
}

uint32_t nextPageOffset(File &f, uint32_t startPos) {
  BookReadStream stream(f);
  return nextPageOffset(stream, startPos);
}

uint32_t nextPageOffset(IReadStream &stream, uint32_t startPos) {
  LayoutMetrics m;
  return prepareBody(stream, startPos, m);
}

String bookmarkLabelAt(File &f, const String &path, uint32_t off, int page) {
  BookReadStream raw(f);
  if (!isMarkdownBookPath(path))
    return readBookmarkLabelAtOffset(raw, off, page);
  MdReadStream md(raw);
  return readBookmarkLabelAtOffset(md, off, page);
}

// ============================================================================
//  Cross-book offset lookup
// ============================================================================
uint32_t pageOffsetForPage(File &f, const String &path, int page, PageLookupProgress progress,
                           void *context) {
  if (page < 0)
    page = 0;
  MarkdownForPath markdown(path);

  // On-disk fast path: O(1) seek to the highest cached page <= target.
  // The active reader keeps this file fresh for books it visits; cross-book
  // lookups (web bookmark resolve, page-text export) ride along.
  uint32_t off = 0;
  BookReadStream stream(f);
  int startPage =
      loadOffsetForPageFromDisk(path, stream.size(), Font::layoutForCache(), page, &off);
  if (startPage < 0)
    startPage = 0;

  CpuBurst cpu;
  for (int p = startPage; p < page; p++) {
    if (progress && !progress(uint32_t(p), uint32_t(page), context))
      return kOffsetUnset;
    uint32_t next = nextPageOffset(stream, off);
    if (next == off)
      break;
    off = next;
    if ((p & 31) == 0)
      delay(1);
  }
  return off;
}

uint32_t resolveBookmarkOffset(const String &path, uint32_t page, uint32_t storedOffset,
                               PageLookupProgress progress, void *context) {
  File f = FS.open(path, "r");
  if (!f)
    return 0;

  size_t size = bookLogicalSize(f);
  if (storedOffset != kOffsetUnset && storedOffset < size) {
    f.close();
    return storedOffset;
  }

  uint32_t off = pageOffsetForPage(f, path, page, progress, context);
  f.close();
  return off;
}
