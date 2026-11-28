// md_twin — off-device twin of the Pala One reader's body-text renderer.
//
// Builds the firmware's own paginator.cpp / font.cpp / text.cpp against
// host shims (framebuffer-backed u8g2, in-memory File/FS, prefs) and
// either:
//   * writes a self-contained HTML reader (pages as 250x122 bitmaps, one
//     "device button" with the same short/double-press navigation),
//   * writes a PNG strip of selected pages, and/or
//   * runs a checker: for every visible glyph, the face the page draw used
//     must equal the face from resolving the whole paragraph without any
//     line or page breaks.
//
// Usage: md_twin BOOK.md [options]      (see printUsage below)

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "src/hal/display.h"
#include "src/pure/md_style.h"
#include "src/pure/paths.h"
#include "src/state.h"
#include "src/storage/page_cache.h"
#include "src/ui/font.h"
#include "src/ui/statusbar.h"
#include "src/ui/text.h"
#ifndef MD_TWIN_LEGACY
#include "src/pure/md_stream.h"
#endif

// Private copy of the italic tables: font.cpp's copy has internal linkage,
// so faces are identified by content (see faceOf), not by pointer.
#include "helvetica_italic_u8g2_fonts.h"
#include "src/ui/language_fonts.h"

// ---------------------------------------------------------------------------
//  Platform globals the firmware sources link against.
// ---------------------------------------------------------------------------
TwinFS FS;
TwinPrefs prefs;
TwinFramebuffer gfx;
U8G2_FOR_ADAFRUIT_GFX u8g2;
void (*g_twinPrintHook)(Print* p, const char* s) = nullptr;

static int g_reserve = STATUS_H;
int Statusbar::reserveH() { return g_reserve; }

int loadOffsetForPageFromDisk(const String&, size_t, const PageCacheLayout&, int, uint32_t*) {
  return -1;  // no on-disk cache in the twin: always paginate from byte 0
}

// ---------------------------------------------------------------------------
//  Face identification + draw capture
// ---------------------------------------------------------------------------
enum Face : uint8_t { kRegular = 0, kBold = 1, kItalic = 2, kBoldItalic = 3, kOther = 9 };
static const char* kFaceName[] = {"regular", "bold", "italic", "bold-italic"};

static Face faceOf(const uint8_t* font) {
  struct Known { const uint8_t* data; Face face; };
  static const Known known[] = {
    {pala_font_sans_r08, kRegular}, {pala_font_sans_r10, kRegular},
    {pala_font_sans_r12, kRegular}, {pala_font_sans_r14, kRegular},
    {pala_font_sans_b08, kBold},    {pala_font_sans_b10, kBold},
    {pala_font_sans_b12, kBold},    {pala_font_sans_b14, kBold},
    {u8g2_font_helvI08_te, kItalic},  {u8g2_font_helvI10_te, kItalic},
    {u8g2_font_helvI12_te, kItalic},  {u8g2_font_helvI14_te, kItalic},
    {u8g2_font_helvBI08_te, kBoldItalic}, {u8g2_font_helvBI10_te, kBoldItalic},
    {u8g2_font_helvBI12_te, kBoldItalic}, {u8g2_font_helvBI14_te, kBoldItalic},
  };
  for (const Known& k : known) {
    if (font == k.data || memcmp(font, k.data, 96) == 0) return k.face;
  }
  return kOther;
}

struct Glyph {
  uint32_t cp;
  Face face;
  int page;
};

static bool isSpaceCp(uint32_t cp) {
  return cp == ' ' || cp == '\t' || cp == '\r' || cp == '\n' || cp == 0xA0;
}

static uint32_t nextCp(const char*& s) {
  uint8_t b = (uint8_t)*s++;
  if (b < 0x80) return b;
  int extra = (b & 0xE0) == 0xC0 ? 1 : (b & 0xF0) == 0xE0 ? 2 : (b & 0xF8) == 0xF0 ? 3 : 0;
  uint32_t cp = b & (0x3F >> extra);
  for (int i = 0; i < extra && (*s & 0xC0) == 0x80; i++) cp = (cp << 6) | (*s++ & 0x3F);
  return cp;
}

static std::vector<Glyph>* g_capture = nullptr;
static int g_capturePage = 0;

static bool g_trace = false;  // MD_TWIN_TRACE=1: log every print call

static void capturePrint(Print*, const char* s) {
  if (!g_capture) return;
  Face f = faceOf(u8g2.u8g2.font);
  if (g_trace) {
    fprintf(stderr, "p.%d x=%d y=%d t=%d %-11s \"%s\"\n", g_capturePage + 1, u8g2.getCursorX(),
            u8g2.getCursorY(), u8g2.u8g2.font_decode.is_transparent, f == kOther ? "other" : kFaceName[f], s);
  }
  while (*s) {
    uint32_t cp = nextCp(s);
    if (!isSpaceCp(cp)) g_capture->push_back({cp, f, g_capturePage});
  }
}

void twinCaptureGlyph(U8G2_FOR_ADAFRUIT_GFX& renderer, uint16_t cp) {
  if (!g_capture) return;
  Face f = faceOf(renderer.u8g2.font);
  if (g_trace) {
    fprintf(stderr, "p.%d x=%d y=%d %-11s U+%04X\n", g_capturePage + 1, renderer.getCursorX(),
            renderer.getCursorY(), f == kOther ? "other" : kFaceName[f], cp);
  }
  if (!isSpaceCp(cp)) g_capture->push_back({cp, f, g_capturePage});
}

static void appendUtf8(std::string& out, uint32_t cp) {
  if (cp < 0x80) out += (char)cp;
  else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
  else if (cp < 0x10000) {
    out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F));
    out += (char)(0x80 | (cp & 0x3F));
  } else {
    out += (char)(0xF0 | (cp >> 18)); out += (char)(0x80 | ((cp >> 12) & 0x3F));
    out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F));
  }
}

// ---------------------------------------------------------------------------
//  Reference faces: the whole book resolved paragraph by paragraph, with no
//  line or page breaks involved.
// ---------------------------------------------------------------------------
static void refRun(std::vector<Glyph>& out, const char* seg, int len, bool bold, bool italic) {
  std::string tmp(seg, (size_t)len);
  const char* s = tmp.c_str();
  Face f = (Face)((bold ? kBold : 0) | (italic ? kItalic : 0));
  while (*s) {
    uint32_t cp = nextCp(s);
    if (!isSpaceCp(cp)) out.push_back({cp, f, -1});
  }
}

#ifdef MD_TWIN_LEGACY
// v2 semantics applied to a whole source line: heading = the line starts
// with `# `, emphasis = the toggle lexer over the full line.
static std::vector<Glyph> referenceGlyphs(const std::vector<uint8_t>& book) {
  std::vector<Glyph> out;
  std::string line;
  auto flush = [&]() {
    const char* text = nullptr;
    const bool heading = mdAtxHeading(line.c_str(), &text) > 0;
    forEachMdStyleRun(text, [&](const char* seg, int len, bool b, bool i) {
      refRun(out, seg, len, b || heading, i);
    });
    line.clear();
  };
  for (uint8_t c : book) {
    if (c == '\r') continue;
    if (c == '\n') flush(); else line += (char)c;
  }
  flush();
  return out;
}
#else
// Read the markdown stream front to back (no seeks) and walk each
// paragraph's control bytes from a fresh state.
static std::vector<Glyph> referenceGlyphs(const std::vector<uint8_t>& book) {
  std::vector<Glyph> out;
  String raw;
  raw.reserve(book.size());
  for (uint8_t c : book) raw += (char)c;
  StringReadStream inner(raw);
  MdReadStream md(inner);
  md.seek(0);
  std::string line;
  auto flush = [&]() {
    // The reader draws a bullet as a dot, not as the `-`/`+`/`*` glyph.
    const size_t item = line.find(kMdListItem);
    if (item != std::string::npos && item > 0 && strchr("-+*", line[item - 1])) line[item - 1] = ' ';
    MdStyleState st;
    forEachMdStyleRun(line.data(), line.size(), [&](const char* seg, int len, bool b, bool i) {
      refRun(out, seg, len, b, i);
    }, &st);
    line.clear();
  };
  while (md.available()) {
    int c = md.read();
    if (c < 0) break;
    if (c == '\r') continue;
    if (c == '\n') flush(); else line += (char)c;
  }
  flush();
  return out;
}

// Random access must match a front-to-back read: seek to pseudo-random
// offsets, compare the next bytes and styleAt() with the sequential pass.
// Returns the number of disagreeing offsets.
static int streamRandomAccessCheck(const std::vector<uint8_t>& book, int probes) {
  String raw;
  raw.reserve(book.size());
  for (uint8_t c : book) raw += (char)c;
  StringReadStream seqIn(raw);
  MdReadStream seq(seqIn);
  seq.seek(0);
  std::vector<char> resolved;
  std::vector<MdStyleState> style;  // style before each byte
  resolved.reserve(book.size());
  style.reserve(book.size() + 1);
  MdStyleState st;
  while (seq.available()) {
    style.push_back(st);
    int c = seq.read();
    if (c < 0) break;
    resolved.push_back((char)c);
    if (c == '\n') st = MdStyleState{};
    else if (mdIsControl((char)c)) mdApplyControl((char)c, st);
  }

  int bad = 0;
  uint32_t lcg = 12345;
  StringReadStream rndIn(raw);
  for (int i = 0; i < probes && !resolved.empty(); i++) {
    lcg = lcg * 1664525u + 1013904223u;
    const uint32_t pos = lcg % (uint32_t)resolved.size();
    MdReadStream rnd(rndIn);  // fresh stream: no unit cached, like a page draw
    MdStyleState got = rnd.styleAt(pos);
    const MdStyleState& want = style[pos];
    bool ok = got.bold == want.bold && got.italic == want.italic && got.heading == want.heading;
    rnd.seek(pos);
    for (uint32_t k = pos; ok && k < pos + 64 && k < resolved.size(); k++) {
      ok = rnd.read() == (uint8_t)resolved[k];
    }
    if (!ok) {
      if (bad < 5) printf("   random access mismatch at byte %u\n", pos);
      bad++;
    }
  }
  return bad;
}
#endif

// ---------------------------------------------------------------------------
//  Pagination run
// ---------------------------------------------------------------------------
struct Settings {
  int size = 10;
  int gap = 0;
  bool half = false;
  int reserve = STATUS_H;
};

struct Page {
  uint32_t start = 0, end = 0;
  std::vector<uint8_t> bits;  // SCREEN_W*SCREEN_H, 1 = ink
};

struct Mismatch {
  int page;
  size_t glyph;
  Face drawn, expected;
};

struct RunResult {
  std::vector<Page> pages;
  std::vector<Glyph> drawn;
  std::vector<Glyph> expected;
  std::vector<Mismatch> mismatches;
  bool desync = false;
  size_t desyncAt = 0;
};

static void applySettings(const Settings& s, const std::string& path) {
  g_reserve = s.reserve;
  Font::setBodySize(s.size);
  Font::setLineGap(s.gap);
  Font::setBionic(false);
  Font::setHalfParagraphGaps(s.half);
  Font::setMarkdownEnabled(isMarkdownBookPath(String(path.c_str())));
  Font::invalidateLayoutCache();
}

static RunResult runBook(const std::vector<uint8_t>& book, const std::string& path,
                         const Settings& s, bool keepBitmaps) {
  RunResult r;
  applySettings(s, path);
  File f = FS.open(String(path.c_str()), "r");
  g_capture = &r.drawn;
  g_twinPrintHook = capturePrint;
  uint32_t off = 0;
  while (off < book.size() && (int)r.pages.size() < MAX_PAGES) {
    gfx.clear();
    g_capturePage = (int)r.pages.size();
    uint32_t next = drawPageAt(f, off);
    Page p;
    p.start = off;
    p.end = next;
    if (keepBitmaps) p.bits.assign(gfx.px, gfx.px + SCREEN_W * SCREEN_H);
    r.pages.push_back(std::move(p));
    if (next <= off) break;
    off = next;
  }
  g_twinPrintHook = nullptr;
  g_capture = nullptr;

  if (Font::markdownEnabled()) {
    r.expected = referenceGlyphs(book);
    const size_t n = (std::min)(r.drawn.size(), r.expected.size());
    for (size_t i = 0; i < n; i++) {
      if (r.drawn[i].cp != r.expected[i].cp) {
        r.desync = true;
        r.desyncAt = i;
        break;
      }
      if (r.drawn[i].face != r.expected[i].face) {
        r.mismatches.push_back({r.drawn[i].page, i, r.drawn[i].face, r.expected[i].face});
      }
    }
    if (!r.desync && r.drawn.size() != r.expected.size()) {
      r.desync = true;
      r.desyncAt = n;
    }
  }
  return r;
}

// Text around glyph `i` with the mismatching glyph bracketed.
static std::string glyphContext(const std::vector<Glyph>& g, size_t i) {
  std::string s;
  size_t from = i > 24 ? i - 24 : 0;
  size_t to = (std::min)(g.size(), i + 24);
  for (size_t k = from; k < to; k++) {
    if (k == i) s += "[";
    appendUtf8(s, g[k].cp);
    if (k == i) s += "]";
  }
  return s;
}

// ---------------------------------------------------------------------------
//  Output: PNG (stored-deflate, no zlib dependency)
// ---------------------------------------------------------------------------
static uint32_t crc32(const uint8_t* d, size_t n, uint32_t c = 0) {
  c = ~c;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
  }
  return ~c;
}

static void put32(std::string& s, uint32_t v) {
  for (int i = 3; i >= 0; i--) s += (char)((v >> (i * 8)) & 0xFF);
}

static void pngChunk(std::string& out, const char* type, const std::string& data) {
  put32(out, (uint32_t)data.size());
  std::string td = std::string(type, 4) + data;
  out += td;
  put32(out, crc32((const uint8_t*)td.data(), td.size()));
}

static bool writePng(const std::string& path, int w, int h, const std::vector<uint8_t>& gray) {
  std::string raw;
  for (int y = 0; y < h; y++) {
    raw += '\0';
    raw.append((const char*)&gray[(size_t)y * w], (size_t)w);
  }
  std::string z = "\x78\x01";
  size_t pos = 0;
  do {
    size_t n = (std::min<size_t>)(65535, raw.size() - pos);
    z += (char)(pos + n == raw.size() ? 1 : 0);
    z += (char)(n & 0xFF); z += (char)(n >> 8);
    z += (char)(~n & 0xFF); z += (char)((~n >> 8) & 0xFF);
    z.append(raw, pos, n);
    pos += n;
  } while (pos < raw.size());
  uint32_t a = 1, b = 0;
  for (unsigned char c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
  put32(z, (b << 16) | a);

  std::string png = "\x89PNG\r\n\x1a\n";
  std::string ihdr;
  put32(ihdr, (uint32_t)w); put32(ihdr, (uint32_t)h);
  ihdr += (char)8; ihdr += (char)0; ihdr += (char)0; ihdr += (char)0; ihdr += (char)0;
  pngChunk(png, "IHDR", ihdr);
  pngChunk(png, "IDAT", z);
  pngChunk(png, "IEND", "");
  std::ofstream o(path, std::ios::binary);
  o << png;
  return (bool)o;
}

// Pages stacked vertically at `scale`, each with a 1-px frame.
static bool writePagesPng(const std::string& path, const std::vector<const Page*>& pages, int scale) {
  const int pw = SCREEN_W * scale + 2, ph = SCREEN_H * scale + 2, gapPx = 8;
  const int w = pw, h = (int)pages.size() * (ph + gapPx) - gapPx;
  std::vector<uint8_t> img((size_t)w * h, 0xFF);
  for (size_t i = 0; i < pages.size(); i++) {
    const int oy = (int)i * (ph + gapPx);
    for (int y = 0; y < ph; y++) {
      for (int x = 0; x < pw; x++) {
        uint8_t v = 0xEE;
        if (x == 0 || y == 0 || x == pw - 1 || y == ph - 1) v = 0x99;
        else {
          int sx = (x - 1) / scale, sy = (y - 1) / scale;
          if (pages[i]->bits[(size_t)sy * SCREEN_W + sx]) v = 0x18;
        }
        img[(size_t)(oy + y) * w + x] = v;
      }
    }
  }
  return writePng(path, w, h, img);
}

// ---------------------------------------------------------------------------
//  Output: HTML reader
// ---------------------------------------------------------------------------
static std::string b64(const std::vector<uint8_t>& d) {
  static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string o;
  for (size_t i = 0; i < d.size(); i += 3) {
    uint32_t v = (uint32_t)d[i] << 16;
    if (i + 1 < d.size()) v |= (uint32_t)d[i + 1] << 8;
    if (i + 2 < d.size()) v |= d[i + 2];
    o += t[(v >> 18) & 63];
    o += t[(v >> 12) & 63];
    o += i + 1 < d.size() ? t[(v >> 6) & 63] : '=';
    o += i + 2 < d.size() ? t[v & 63] : '=';
  }
  return o;
}

static std::string jsonStr(const std::string& s) {
  std::string o = "\"";
  for (unsigned char c : s) {
    if (c == '"') o += "\\\"";
    else if (c == '\\') o += "\\\\";
    else if (c == '\n') o += "\\n";
    else if (c == '<') o += "\\u003c";
    else if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
    else o += (char)c;
  }
  return o + "\"";
}

static const char* kHtmlHead = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Pala One Twin</title>
<style>
:root{--bg:#f4f2ec;--fg:#1d1d1b;--mute:#6b6a64;--line:#d9d6cc;--panel:#fffdf7;--accent:#8a3b12;--bad:#b3261e}
@media (prefers-color-scheme:dark){:root:not([data-theme=light]){--bg:#1b1a18;--fg:#ecebe6;--mute:#a19f97;--line:#3a3935;--panel:#24231f;--accent:#e39a6c;--bad:#ff8a80}}
:root[data-theme=dark]{--bg:#1b1a18;--fg:#ecebe6;--mute:#a19f97;--line:#3a3935;--panel:#24231f;--accent:#e39a6c;--bad:#ff8a80}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.45 system-ui,-apple-system,sans-serif}
main{max-width:860px;margin:0 auto;padding:20px 16px 48px}
h1{font-size:18px;margin:0 0 2px}
.meta{color:var(--mute);font-size:13px;margin-bottom:16px}
.device{background:#2b2a27;border-radius:18px;padding:18px;display:flex;gap:16px;align-items:center;justify-content:center;flex-wrap:wrap}
canvas{image-rendering:pixelated;width:100%;max-width:750px;aspect-ratio:250/122;background:#e9e7df;border-radius:4px}
.btn{width:64px;height:64px;border-radius:50%;border:3px solid #111;background:radial-gradient(#5b5a55,#3a3935);color:#ddd;font-size:11px;cursor:pointer;user-select:none}
.btn:active{background:#222}
.row{display:flex;gap:10px;align-items:center;flex-wrap:wrap;margin:14px 0}
.row button,.row input{font:inherit;padding:6px 10px;border:1px solid var(--line);background:var(--panel);color:var(--fg);border-radius:6px}
.row input{width:90px}
.hint{color:var(--mute);font-size:13px}
details{background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:10px 12px;margin-top:10px}
summary{cursor:pointer;font-weight:600}
pre{white-space:pre-wrap;word-break:break-word;font:13px/1.5 ui-monospace,Menlo,monospace;margin:8px 0 0}
.bad{color:var(--bad)}
ul{margin:8px 0 0;padding-left:18px}
</style></head><body><main>
)HTML";

static const char* kHtmlScript = R"HTML(
<script>
const W=250,H=122,S=3;
const cv=document.getElementById('screen'),cx=cv.getContext('2d');
cv.width=W*S;cv.height=H*S;
let cur=0;
function draw(){
  const p=PAGES[cur];const bin=atob(p.b);const img=cx.createImageData(W*S,H*S);
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const bit=y*W+x;const on=(bin.charCodeAt(bit>>3)>>(7-(bit&7)))&1;const v=on?24:233;
    for(let dy=0;dy<S;dy++)for(let dx=0;dx<S;dx++){const i=((y*S+dy)*W*S+(x*S+dx))*4;img.data[i]=v;img.data[i+1]=v-2;img.data[i+2]=on?22:223;img.data[i+3]=255;}
  }
  cx.putImageData(img,0,0);
  document.getElementById('pno').textContent=`Page ${p.n+1} of ${TOTAL}  ·  bytes ${p.s}–${p.e}`;
  document.getElementById('src').textContent=p.src;
  const m=document.getElementById('mis');m.innerHTML='';
  document.getElementById('miscount').textContent=p.m.length?`${p.m.length} face mismatch(es) on this page`:'No face mismatches on this page';
  document.getElementById('miscount').className=p.m.length?'bad':'';
  for(const t of p.m){const li=document.createElement('li');li.textContent=t;m.appendChild(li);}
  document.getElementById('goto').value=p.n+1;
  try{localStorage.setItem('twin-page',String(cur))}catch(e){}
}
function go(d){cur=Math.max(0,Math.min(PAGES.length-1,cur+d));draw();}
// One physical button: clicks within 400 ms are counted like the device's
// gesture detector. 1 = next page (Short), 2 = previous page (Double).
let clicks=0,timer=null;
document.getElementById('dev').addEventListener('click',()=>{clicks++;clearTimeout(timer);
  timer=setTimeout(()=>{if(clicks===1)go(1);else if(clicks===2)go(-1);clicks=0;},400);});
document.getElementById('next').onclick=()=>go(1);
document.getElementById('prev').onclick=()=>go(-1);
document.getElementById('goto').onchange=e=>{const n=parseInt(e.target.value,10)-1;const i=PAGES.findIndex(p=>p.n===n);if(i>=0){cur=i;draw();}};
document.getElementById('nextbad').onclick=()=>{for(let i=cur+1;i<PAGES.length;i++)if(PAGES[i].m.length){cur=i;draw();return;}};
addEventListener('keydown',e=>{if(e.key==='ArrowRight'||e.key===' '){go(1);e.preventDefault();}if(e.key==='ArrowLeft'){go(-1);}});
try{const v=parseInt(localStorage.getItem('twin-page')||'',10);if(v>=0&&v<PAGES.length)cur=v;}catch(e){}
draw();
</script></main></body></html>
)HTML";

static bool writeHtml(const std::string& path, const std::string& title, const std::string& settingsDesc,
                      const std::vector<uint8_t>& book, const RunResult& r, int from, int count) {
  std::ofstream o(path);
  if (!o) return false;
  o << kHtmlHead;
  o << "<h1>" << title << "</h1>\n<div class=\"meta\">" << settingsDesc << " · "
    << r.pages.size() << " pages · " << r.mismatches.size() << " glyph face mismatches"
    << (r.desync ? " · <span class=bad>glyph stream desync</span>" : "") << "</div>\n";
  o << R"HTML(<div class="device"><canvas id="screen"></canvas>
<button class="btn" id="dev" title="Device button: click = next page, double-click = previous page">BTN</button></div>
<div class="row"><button id="prev">◂ Double (prev)</button><button id="next">Short (next) ▸</button>
<label>Page <input id="goto" type="number" min="1"></label><button id="nextbad">Next page with mismatch</button>
<span class="hint">Keys: → / space next, ← prev</span></div>
<div id="pno" class="hint"></div>
<details open><summary id="miscount"></summary><ul id="mis"></ul></details>
<details><summary>Markdown source of this page</summary><pre id="src"></pre></details>
)HTML";
  // Group mismatches by page for the per-page notes.
  std::vector<std::vector<std::string>> notes(r.pages.size());
  for (const Mismatch& m : r.mismatches) {
    if (m.page < 0 || (size_t)m.page >= notes.size() || notes[m.page].size() >= 20) continue;
    notes[m.page].push_back(std::string("drawn ") + kFaceName[m.drawn] + ", expected " +
                            kFaceName[m.expected] + ": …" + glyphContext(r.expected, m.glyph) + "…");
  }
  o << "<script>const TOTAL=" << r.pages.size() << ";const PAGES=[\n";
  const int last = count < 0 ? (int)r.pages.size() : (std::min)((int)r.pages.size(), from + count);
  for (int i = from; i < last; i++) {
    const Page& p = r.pages[(size_t)i];
    std::vector<uint8_t> packed((SCREEN_W * SCREEN_H + 7) / 8, 0);
    for (size_t k = 0; k < p.bits.size(); k++)
      if (p.bits[k]) packed[k >> 3] |= (uint8_t)(0x80 >> (k & 7));
    std::string src(book.begin() + p.start, book.begin() + (std::max)(p.start, p.end));
    o << "{n:" << i << ",s:" << p.start << ",e:" << p.end << ",b:\"" << b64(packed)
      << "\",src:" << jsonStr(src) << ",m:[";
    for (size_t k = 0; k < notes[(size_t)i].size(); k++) o << (k ? "," : "") << jsonStr(notes[(size_t)i][k]);
    o << "]},\n";
  }
  o << "];</script>" << kHtmlScript;
  return (bool)o;
}

// ---------------------------------------------------------------------------
//  CLI
// ---------------------------------------------------------------------------
static void printUsage() {
  fprintf(stderr,
    "usage: md_twin BOOK.md [options]\n"
    "  --size N         body size 8|10|12|14 (default 10)\n"
    "  --sizes all      checker only: run sizes 8,10,12,14\n"
    "  --gap N          extra line gap 0..4 (default 0)\n"
    "  --half           half-height paragraph gaps\n"
    "  --status MODE    full|minimal|hidden statusbar reserve (default full)\n"
    "  --check          compare drawn faces with whole-paragraph faces\n"
    "  --html OUT       write the HTML reader\n"
    "  --png OUT        write selected pages as one PNG (scaled x3)\n"
    "  --pages A-B      page range (1-based) for --html / --png\n"
    "  --find TEXT      select the page containing the first TEXT match\n"
    "  --around N       with --find: include N pages either side (default 0)\n");
}

int main(int argc, char** argv) {
  if (argc < 2) { printUsage(); return 2; }
  std::string bookPath = argv[1];
  Settings st;
  bool check = false, allSizes = false;
  std::string html, png, find;
  int pageA = -1, pageB = -1, around = 0;
  for (int i = 2; i < argc; i++) {
    std::string a = argv[i];
    auto val = [&]() -> std::string {
      if (i + 1 >= argc) { printUsage(); exit(2); }
      return argv[++i];
    };
    if (a == "--size") st.size = atoi(val().c_str());
    else if (a == "--sizes") allSizes = (val() == "all");
    else if (a == "--gap") st.gap = atoi(val().c_str());
    else if (a == "--half") st.half = true;
    else if (a == "--status") {
      std::string m = val();
      st.reserve = m == "hidden" ? 0 : m == "minimal" ? 1 : STATUS_H;
    }
    else if (a == "--check") check = true;
    else if (a == "--html") html = val();
    else if (a == "--png") png = val();
    else if (a == "--find") find = val();
    else if (a == "--around") around = atoi(val().c_str());
    else if (a == "--pages") {
      std::string r = val();
      size_t d = r.find('-');
      pageA = atoi(r.substr(0, d).c_str()) - 1;
      pageB = d == std::string::npos ? pageA : atoi(r.substr(d + 1).c_str()) - 1;
    }
    else { printUsage(); return 2; }
  }

  std::ifstream in(bookPath, std::ios::binary);
  if (!in) { fprintf(stderr, "cannot read %s\n", bookPath.c_str()); return 2; }
  auto data = std::make_shared<std::vector<uint8_t>>((std::istreambuf_iterator<char>(in)),
                                                     std::istreambuf_iterator<char>());
  // Keep the extension: it decides markdown vs plain, like on the device.
  const std::string devPath = std::string("/book") +
      (bookPath.size() > 3 && bookPath.compare(bookPath.size() - 3, 3, ".md") == 0 ? ".md" : ".txt");
  FS.files[devPath] = data;
  const std::vector<uint8_t>& book = *data;
  u8g2.begin(gfx);
  g_trace = getenv("MD_TWIN_TRACE") != nullptr;

  int failures = 0;
  if (check) {
    std::vector<int> sizes = allSizes ? std::vector<int>{8, 10, 12, 14} : std::vector<int>{st.size};
    for (int sz : sizes) {
      Settings s = st;
      s.size = sz;
      RunResult r = runBook(book, devPath, s, false);
      std::vector<bool> pagesHit(r.pages.size(), false);
      for (const Mismatch& m : r.mismatches) if (m.page >= 0) pagesHit[(size_t)m.page] = true;
      size_t hit = 0;
      for (bool b : pagesHit) hit += b;
      printf("size %2d: %zu pages, %zu glyphs, %zu face mismatches on %zu pages%s\n",
             sz, r.pages.size(), r.drawn.size(), r.mismatches.size(), hit,
             r.desync ? ", GLYPH STREAM DESYNC" : "");
      if (r.desync) {
        printf("   desync at glyph %zu: drawn …%s… expected …%s…\n", r.desyncAt,
               glyphContext(r.drawn, r.desyncAt).c_str(), glyphContext(r.expected, r.desyncAt).c_str());
      }
      int shown = 0;
      int lastPage = -1;
      for (const Mismatch& m : r.mismatches) {
        if (m.page == lastPage) continue;  // one example per page
        lastPage = m.page;
        if (shown++ >= 8) break;
        printf("   p.%d drawn %s, expected %s: …%s…\n", m.page + 1, kFaceName[m.drawn],
               kFaceName[m.expected], glyphContext(r.expected, m.glyph).c_str());
      }
      if (!r.mismatches.empty() || r.desync) failures++;
    }
#ifndef MD_TWIN_LEGACY
    if (isMarkdownBookPath(String(devPath.c_str()))) {
      const int probes = 5000;
      const int bad = streamRandomAccessCheck(book, probes);
      printf("stream: %d of %d random seeks disagree with a sequential read\n", bad, probes);
      if (bad) failures++;
    }
#endif
  }

  if (!html.empty() || !png.empty()) {
    RunResult r = runBook(book, devPath, st, true);
    int from = 0, count = -1;
    if (!find.empty()) {
      std::string all(book.begin(), book.end());
      size_t pos = all.find(find);
      if (pos == std::string::npos) { fprintf(stderr, "--find: not found\n"); return 2; }
      for (size_t i = 0; i < r.pages.size(); i++) {
        if (r.pages[i].start <= pos && pos < r.pages[i].end) {
          from = (std::max)(0, (int)i - around);
          count = (int)i + around + 1 - from;
          break;
        }
      }
    } else if (pageA >= 0) {
      from = pageA;
      count = pageB - pageA + 1;
    }
    from = (std::min)(from, (int)r.pages.size() - 1);
    if (count < 0 || from + count > (int)r.pages.size()) count = (int)r.pages.size() - from;

    char desc[160];
    snprintf(desc, sizeof desc, "Helvetica %d · line gap %d%s · statusbar reserve %dpx",
             st.size, st.gap, st.half ? " · half gaps" : "", st.reserve);
    std::string title = bookPath.substr(bookPath.find_last_of('/') + 1);
    if (!html.empty()) {
      if (!writeHtml(html, title, desc, book, r, from, count)) { fprintf(stderr, "cannot write %s\n", html.c_str()); return 2; }
      printf("wrote %s (pages %d-%d of %zu)\n", html.c_str(), from + 1, from + count, r.pages.size());
    }
    if (!png.empty()) {
      std::vector<const Page*> sel;
      for (int i = from; i < from + count && sel.size() < 40; i++) sel.push_back(&r.pages[(size_t)i]);
      if (!writePagesPng(png, sel, 3)) { fprintf(stderr, "cannot write %s\n", png.c_str()); return 2; }
      printf("wrote %s (pages %d-%d)\n", png.c_str(), from + 1, from + (int)sel.size());
    }
  }
  return failures ? 1 : 0;
}
