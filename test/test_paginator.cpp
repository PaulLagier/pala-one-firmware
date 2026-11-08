#include <vector>

#include "test_framework.h"
#include "pure/md_stream.h"
#include "pure/md_style.h"
#include "pure/paginator.h"

namespace {

// Fixed-width measurer: every byte is 1 unit wide. Multi-byte UTF-8 chars are
// therefore "wider" than one column. That's fine for tests focused on
// wrapping behavior — the engine only cares about ordering of widths.
auto byteWidth = [](const char* s) -> int {
  return s ? (int)std::strlen(s) : 0;
};

LayoutMetrics m(int width, int lines) {
  LayoutMetrics lm;
  lm.maxWidth = width;
  lm.maxLines = lines;
  lm.ascent = 8;
  lm.descent = -2;
  lm.lineH = 12;
  return lm;
}

std::vector<String> linesOf(const String& text, const LayoutMetrics& metrics, uint32_t* outNext = nullptr) {
  StringReadStream in(text);
  std::vector<String> lines;
  uint32_t next = paginatePage(in, 0, metrics, byteWidth,
                               [&](const char* buf, size_t /*len*/) {
                                 lines.push_back(String(buf));
                               });
  if (outNext) *outNext = next;
  return lines;
}

}  // namespace

TEST_CASE("paginator wraps at spaces between words") {
  // Width 10 (chars), 3 lines max. "the quick brown fox jumps" — words split at spaces.
  auto lines = linesOf("the quick brown fox", m(10, 3));
  REQUIRE(lines.size() >= 1u);
  CHECK_EQ(lines[0], String("the quick"));  // 9 chars fits
}

TEST_CASE("paginator preserves explicit newlines as line breaks") {
  auto lines = linesOf("alpha\nbeta\ngamma", m(50, 5));
  REQUIRE(lines.size() == 3u);
  CHECK_EQ(lines[0], String("alpha"));
  CHECK_EQ(lines[1], String("beta"));
  CHECK_EQ(lines[2], String("gamma"));
}

TEST_CASE("paginator stops at maxLines and returns next offset") {
  String text = "one\ntwo\nthree\nfour\nfive";
  uint32_t next = 0;
  auto lines = linesOf(text, m(50, 2), &next);
  CHECK_EQ(lines.size(), 2u);
  CHECK_EQ(lines[0], String("one"));
  CHECK_EQ(lines[1], String("two"));
  CHECK(next > 0u);
  // Next offset should point past "one\ntwo\n"
  CHECK_EQ(next, (uint32_t)8);
}

TEST_CASE("paginator hard-breaks a single oversized word") {
  // Width 5, "abcdefghij" doesn't fit anywhere — must hard-break.
  auto lines = linesOf("abcdefghij", m(5, 5));
  REQUIRE(lines.size() == 2u);
  CHECK_EQ(lines[0], String("abcde"));
  CHECK_EQ(lines[1], String("fghij"));
}

TEST_CASE("paginator does not emit blank lines from leading whitespace") {
  auto lines = linesOf("   hello", m(50, 3));
  REQUIRE(lines.size() == 1u);
  CHECK_EQ(lines[0], String("hello"));
}

TEST_CASE("paginator trims trailing spaces on emitted lines") {
  auto lines = linesOf("hello   \nworld", m(50, 3));
  REQUIRE(lines.size() == 2u);
  CHECK_EQ(lines[0], String("hello"));
  CHECK_EQ(lines[1], String("world"));
}

TEST_CASE("paginator splits after punctuation when line would overflow") {
  // "abc,def" — width 4. After "abc," the line is 4 chars, then "def" added would overflow.
  auto lines = linesOf("abc,def", m(4, 3));
  REQUIRE(lines.size() == 2u);
  CHECK_EQ(lines[0], String("abc,"));
  CHECK_EQ(lines[1], String("def"));
}

TEST_CASE("paginator next-offset advances even on empty page") {
  StringReadStream in("");
  uint32_t next = paginatePage(in, 0, m(50, 3), byteWidth, nullptr);
  // safeReturn guarantees next > startPos
  CHECK(next >= 1u);
}

TEST_CASE("paginator handles UTF-8 multibyte characters without splitting them") {
  // "café" — 'é' is 2 bytes (0xC3 0xA9). Width 100 fits all; check single line.
  auto lines = linesOf("café", m(100, 3));
  REQUIRE(lines.size() == 1u);
  CHECK_EQ(lines[0], String("café"));
}

TEST_CASE("height based line budgeting works as expected") {
  auto lines = linesOf("One\nTwo\nThree\nFour\nFive\nSix\nSeven\nEight\n", m(50, 5));
  CHECK_EQ(lines.size(), 5u);
  CHECK_EQ(lines[0], String("One"));
  CHECK_EQ(lines[1], String("Two"));
  CHECK_EQ(lines[2], String("Three"));
  CHECK_EQ(lines[3], String("Four"));
  CHECK_EQ(lines[4], String("Five"));
}

TEST_CASE("changing paragraph height allows more lines") {
  auto lm = m(50, 10);
  auto lines = linesOf("One\n\nTwo\n\nThree\n\nFour\n\nFive\n\nSix\n\nSeven\n\nEight\n", lm);
  CHECK_EQ(lines.size(), 10u);
  CHECK_EQ(lines[0], String("One"));
  CHECK_EQ(lines[2], String("Two"));
  CHECK_EQ(lines[4], String("Three"));
  CHECK_EQ(lines[6], String("Four"));
  CHECK_EQ(lines[8], String("Five"));
  
  lm.paragraphGapH = lm.lineH / 2;
  lines = linesOf("One\n\nTwo\n\nThree\n\nFour\n\nFive\n\nSix\n\nSeven\n\nEight\n", lm);
  CHECK_EQ(lines.size(), 13u);
  CHECK_EQ(lines[0], String("One"));
  CHECK_EQ(lines[2], String("Two"));
  CHECK_EQ(lines[4], String("Three"));
  CHECK_EQ(lines[6], String("Four"));
  CHECK_EQ(lines[8], String("Five"));
  CHECK_EQ(lines[10], String("Six"));
  CHECK_EQ(lines[12], String("Seven"));
}

TEST_CASE("skip empty lines at start of page") {
  auto lines = linesOf("\n\nOne\nTwo\nThree\nFour\nFive\nSix\nSeven\nEight\n", m(50, 3));
  CHECK_EQ(lines.size(), 3u);
  CHECK_EQ(lines[0], String("One"));
  CHECK_EQ(lines[1], String("Two"));
  CHECK_EQ(lines[2], String("Three"));
}
TEST_CASE("paginator bounds lines even when glyphs have zero measured width") {
  std::string text(1600, 'x');
  StringReadStream in(text.c_str());
  LayoutMetrics metrics=m(250,32);
  size_t bytes=0;
  auto next=paginatePage(in,0,metrics,[](const char*){return 0;},
    [&](const char* line,size_t len){CHECK(len<256);CHECK_EQ(strlen(line),len);bytes+=len;});
  CHECK_EQ(next,(uint32_t)text.size());CHECK_EQ(bytes,text.size());
}
TEST_CASE("paginator keeps UTF-8 intact at token buffer capacity") {
  std::string text;for(int i=0;i<600;++i)text+="é";
  StringReadStream in(text.c_str());uint32_t pos=0;std::string result;
  while(pos<text.size()){
    auto next=paginatePage(in,pos,m(5000,2),[](const char*){return 0;},
      [&](const char* line,size_t len){CHECK(len%2==0);result.append(line,len);});
    REQUIRE(next>pos);pos=next;
  }
  CHECK(result==text);
}

TEST_CASE("paginator does not read another position when seek fails") {
  StringReadStream in("abcdef");in.seek(2);
  auto next=paginatePage(in,100,m(10,2),byteWidth,nullptr);
  CHECK_EQ(next,100u);CHECK_EQ(in.position(),2u);
}

// Markdown helpers: width 1 per visible byte (2 when styled), control bytes 0.
namespace {
int mdWidth(const char* s, const MdStyleState& from, bool styledDouble) {
  MdStyleState tmp = from;
  int w = 0;
  forEachMdStyleRun(s, [&](const char* /*seg*/, int len, bool bold, bool italic) {
    w += len * ((styledDouble && (bold || italic)) ? 2 : 1);
  }, &tmp);
  return w;
}

String stripped(const char* s) {
  std::string o;
  for (; *s; s++) if (!mdIsControl(*s)) o += *s;
  return String(o.c_str());
}
}  // namespace

TEST_CASE("paginator soft-wrap commits style; hard newline resets") {
  MdStyleState st;
  std::vector<String> lines;
  StringReadStream raw("hello *world there*\nplain");
  MdReadStream in(raw);
  auto measure = [&](const char* s) { return mdWidth(s, st, false); };
  bool sawSoftCommit = false;
  bool sawResetAfterSoft = false;
  paginatePage(
      in, 0, m(12, 5), measure,
      [&](const char* buf, size_t) { lines.push_back(stripped(buf)); },
      [&](const char* buf, size_t len) {
        sawSoftCommit = true;
        mdAdvanceStyle(buf, len, &st);
        CHECK(st.isItalic());  // open * on first visual line
      },
      [&]() {
        if (sawSoftCommit) sawResetAfterSoft = true;
        st = MdStyleState{};
      });

  REQUIRE(lines.size() == 3u);
  CHECK_EQ(lines[0], String("hello world"));
  CHECK_EQ(lines[1], String("there"));
  CHECK_EQ(lines[2], String("plain"));
  CHECK(sawSoftCommit);
  CHECK(sawResetAfterSoft);
  CHECK(!st.isItalic());
  CHECK(!st.isBold());
}

TEST_CASE("paginator measures full line so mid-line **bold** wrap uses bold widths") {
  // `**bb cc**`: content widths 2+2+1 space, all bold → 4+2+4 = 10.
  // Tail-only measure of ` cc` starts roman → space 1 + `cc` 2 = 3, so
  // `bb `(6) + 3 = 9, which fits maxWidth 8. Full-line measure is 10 and
  // must wrap `cc` onto the next visual line.
  MdStyleState st;
  std::vector<String> lines;
  StringReadStream raw("**bb cc**");
  MdReadStream in(raw);
  auto measure = [&](const char* s) { return mdWidth(s, st, true); };
  paginatePage(
      in, 0, m(8, 3), measure,
      [&](const char* buf, size_t) { lines.push_back(stripped(buf)); },
      [&](const char* buf, size_t len) { mdAdvanceStyle(buf, len, &st); },
      [&]() { st = MdStyleState{}; });

  REQUIRE(lines.size() == 2u);
  CHECK_EQ(lines[0], String("bb"));
  CHECK_EQ(lines[1], String("cc"));
}

TEST_CASE("paginator page start keeps open italic; styleAt agrees") {
  const char* src = "hello *world there extra*";
  MdStyleState st;
  auto measure = [&](const char* s) { return mdWidth(s, st, false); };
  StringReadStream raw(src);
  MdReadStream in(raw);
  uint32_t next = paginatePage(
      in, 0, m(12, 1), measure, nullptr,
      [&](const char* buf, size_t len) { mdAdvanceStyle(buf, len, &st); },
      [&]() { st = MdStyleState{}; });

  CHECK(st.isItalic());
  CHECK(!st.isBold());
  CHECK(next > 0u);

  StringReadStream raw2(src);
  MdReadStream fresh(raw2);
  MdStyleState seeded = fresh.styleAt(next);
  CHECK(seeded.isItalic());
  CHECK(!seeded.isBold());
}

TEST_CASE("paginator resets style on a newline at the top of a page") {
  int resets = 0;
  StringReadStream in("\n\nword");
  paginatePage(
      in, 0, m(50, 3), [](const char* s) { return (int)strlen(s); }, nullptr,
      [](const char*, size_t) {}, [&]() { resets++; });
  CHECK(resets >= 2);  // both leading newlines, although nothing was drawn yet
}

TEST_CASE("paginator caps lines of zero-width bytes at the line buffer") {
  // 600 hidden bytes then text: widths never overflow, the byte cap must.
  std::string src(600, kMdHidden);
  src += " tail";
  StringReadStream in(src.c_str());
  std::vector<size_t> lens;
  paginatePage(
      in, 0, m(50, 10), [](const char* s) {
        int w = 0;
        for (; *s; s++) w += mdIsControl(*s) ? 0 : 1;
        return w;
      },
      [&](const char*, size_t len) { lens.push_back(len); },
      [](const char*, size_t) {}, []() {});
  REQUIRE(!lens.empty());
  for (size_t n : lens) CHECK(n < 256u);
}
