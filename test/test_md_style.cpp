#include <cstring>
#include <string>
#include <vector>

#include "test_framework.h"
#include "pure/bookmark_label.h"
#include "pure/md_stream.h"
#include "pure/md_style.h"

namespace {

// Resolve one paragraph and render it as tagged text: <b>, <i>, <bi>.
// Adjacent runs with the same face are merged, so hidden bytes don't show.
std::string styled(const char* src, bool paragraphStart = true) {
  std::string buf(src);
  std::vector<MdDelim> scratch(kMdMaxDelims);
  mdResolveUnit(&buf[0], buf.size(), paragraphStart, scratch.data(), scratch.size());

  std::string out;
  std::string open;
  forEachMdStyleRun(buf.data(), buf.size(), [&](const char* seg, int len, bool b, bool i) {
    std::string tag = b && i ? "bi" : b ? "b" : i ? "i" : "";
    if (tag != open) {
      if (!open.empty()) out += "</" + open + ">";
      if (!tag.empty()) out += "<" + tag + ">";
      open = tag;
    }
    out.append(seg, (size_t)len);
  });
  if (!open.empty()) out += "</" + open + ">";
  return out;
}

// Resolve one paragraph and show its indent structure: kMdIndent as `>`,
// kMdListItem as `|`, other control bytes dropped.
std::string indents(const char* src) {
  std::string buf(src);
  std::vector<MdDelim> scratch(kMdMaxDelims);
  mdResolveUnit(&buf[0], buf.size(), true, scratch.data(), scratch.size());
  std::string out;
  for (char c : buf) {
    if (c == kMdIndent) out += '>';
    else if (c == kMdListItem) out += '|';
    else if (!mdIsControl(c)) out += c;
  }
  return out;
}

// Read a whole document through MdReadStream, one paragraph per entry.
std::vector<std::string> styledDoc(const char* src) {
  StringReadStream in(src);
  MdReadStream md(in);
  md.seek(0);
  std::vector<std::string> paras(1);
  std::string open;
  MdStyleState st;
  std::string run;
  auto flushRun = [&]() {
    std::string tag = st.isBold() && st.isItalic() ? "bi" : st.isBold() ? "b" : st.isItalic() ? "i" : "";
    if (!run.empty()) {
      if (tag != open) {
        if (!open.empty()) paras.back() += "</" + open + ">";
        if (!tag.empty()) paras.back() += "<" + tag + ">";
        open = tag;
      }
      paras.back() += run;
      run.clear();
    }
  };
  while (md.available()) {
    int c = md.read();
    if (c == '\n') {
      flushRun();
      if (!open.empty()) paras.back() += "</" + open + ">";
      open.clear();
      st = MdStyleState{};
      paras.emplace_back();
    } else if (mdIsControl((char)c)) {
      flushRun();
      mdApplyControl((char)c, st);
    } else {
      run += (char)c;
    }
  }
  flushRun();
  if (!open.empty()) paras.back() += "</" + open + ">";
  return paras;
}

}  // namespace

// ---------------------------------------------------------------------------
//  Emphasis
// ---------------------------------------------------------------------------
TEST_CASE("md_style: plain text is one body run") {
  CHECK_EQ(styled("hello world"), std::string("hello world"));
}

TEST_CASE("md_style: paired ** and * yield bold and italic spans") {
  CHECK_EQ(styled("say **hi** now"), std::string("say <b>hi</b> now"));
  CHECK_EQ(styled("say *hi* now"), std::string("say <i>hi</i> now"));
}

TEST_CASE("md_style: *** yields bold+italic") {
  CHECK_EQ(styled("***both***"), std::string("<bi>both</bi>"));
  CHECK_EQ(styled("***a** b*"), std::string("<bi>a</bi><i> b</i>"));
}

TEST_CASE("md_style: nesting both ways") {
  CHECK_EQ(styled("**bold *and italic* bold**"),
           std::string("<b>bold </b><bi>and italic</bi><b> bold</b>"));
  CHECK_EQ(styled("*it **bold** it*"),
           std::string("<i>it </i><bi>bold</bi><i> it</i>"));
}

TEST_CASE("md_style: nested italic keeps outer span open") {
  // Depth counters: the inner close must not end the outer span.
  CHECK_EQ(styled("*a *b* c*"), std::string("<i>a b c</i>"));
}

TEST_CASE("md_style: unpaired ** after italic dialogue does not bold the paragraph") {
  // House of Hades: the bug that bolded whole paragraphs.
  CHECK_EQ(styled("*Please, Dad*, **she found herself praying. *I* have *to find a way.*"),
           std::string("<i>Please, Dad</i>, she found herself praying. <i>I</i> have "
                       "<i>to find a way.</i>"));
  CHECK_EQ(styled("'*They?*' **Annabeth asked."),
           std::string("'<i>They?</i>' Annabeth asked."));
}

TEST_CASE("md_style: unpaired markers against a word are hidden, free ones stay") {
  CHECK_EQ(styled("an *open span"), std::string("an open span"));
  CHECK_EQ(styled("*"), std::string("*"));
  CHECK_EQ(styled("* * *"), std::string("* * *"));
  CHECK_EQ(styled("2 * 3 = 6"), std::string("2 * 3 = 6"));
}

TEST_CASE("md_style: rule of 3 — *a**b* stays one italic span") {
  CHECK_EQ(styled("*this is**a test*"), std::string("<i>this isa test</i>"));
}

TEST_CASE("md_style: intraword emphasis") {
  CHECK_EQ(styled("un*frigging*believable"), std::string("un<i>frigging</i>believable"));
}

TEST_CASE("md_style: flanking uses Unicode punctuation") {
  // Curly quotes are punctuation, so `’*` still opens after the quote.
  CHECK_EQ(styled("\xE2\x80\x98*Hi*\xE2\x80\x99 she said"),
           std::string("\xE2\x80\x98<i>Hi</i>\xE2\x80\x99 she said"));
}

// ---------------------------------------------------------------------------
//  Escapes, links, block prefixes
// ---------------------------------------------------------------------------
TEST_CASE("md_style: backslash escapes hide the backslash, keep the char") {
  CHECK_EQ(styled("Disney\\*Hyperion"), std::string("Disney*Hyperion"));
  CHECK_EQ(styled("1\\. Schreiben"), std::string("1. Schreiben"));
  CHECK_EQ(styled("\\[pl.] and \\*not italic\\*"), std::string("[pl.] and *not italic*"));
  CHECK_EQ(styled("a\\b"), std::string("a\\b"));  // not punctuation: literal
}

TEST_CASE("md_style: links keep text, hide brackets and URL") {
  CHECK_EQ(styled("see [puffin.co.uk](http://www.puffin.co.uk) now"),
           std::string("see puffin.co.uk now"));
  CHECK_EQ(styled("**[www.puffin.co.uk](http://www.puffin.co.uk)**"),
           std::string("<b>www.puffin.co.uk</b>"));
  CHECK_EQ(styled("[*Benedict Wells*](http://x.ch/a.html)"), std::string("<i>Benedict Wells</i>"));
  CHECK_EQ(styled("[not a link] (x)"), std::string("[not a link] (x)"));
}

TEST_CASE("md_style: ATX headings are bold, prefix hidden") {
  CHECK_EQ(styled("# Title"), std::string("<b>Title</b>"));
  CHECK_EQ(styled("### Deep *one* ###"), std::string("<b>Deep </b><bi>one</bi>"));
  CHECK_EQ(styled("#hashtag"), std::string("#hashtag"));
  CHECK_EQ(styled("####### seven"), std::string("####### seven"));
  CHECK_EQ(styled("# Title", /*paragraphStart=*/false), std::string("# Title"));
}

TEST_CASE("md_style: quote markers become indent levels") {
  CHECK_EQ(styled("> *Sit tight.*"), std::string("<i>Sit tight.</i>"));
  CHECK_EQ(indents("> > *Connor,*"), std::string(">>Connor,"));
  CHECK_EQ(indents(">no space"), std::string(">no space"));
}

TEST_CASE("md_style: list markers end in a list-item byte") {
  CHECK_EQ(indents("+ item"), std::string("+|item"));
  CHECK_EQ(indents("- item"), std::string("-|item"));
  CHECK_EQ(indents("* *em* item"), std::string("*|em item"));
  CHECK_EQ(styled("* *em* item"), std::string("*<i>em</i> item"));
  CHECK_EQ(indents("12. twelve"), std::string("12.|twelve"));
  CHECK_EQ(indents("3) three"), std::string("3)|three"));
  CHECK_EQ(indents("> + quoted"), std::string(">+|quoted"));
  CHECK_EQ(indents("# 1. heading"), std::string("1. heading"));
}

TEST_CASE("md_style: two leading spaces per nesting level") {
  CHECK_EQ(indents("  + nested"), std::string(">+|nested"));
  CHECK_EQ(indents("    1. deeper"), std::string(">>1.|deeper"));
  CHECK_EQ(indents("   + odd"), std::string(">+|odd"));
  CHECK_EQ(indents("  with a Preface by"), std::string("  with a Preface by"));
}

TEST_CASE("md_style: not list markers") {
  CHECK_EQ(indents("* * *"), std::string("* * *"));
  CHECK_EQ(indents("- - -"), std::string("- - -"));
  CHECK_EQ(indents("+word"), std::string("+word"));
  CHECK_EQ(indents("1.5 litres"), std::string("1.5 litres"));
  CHECK_EQ(indents("1999. A year"), std::string("1999.|A year"));
  CHECK_EQ(indents("1\\. Not a list"), std::string("1. Not a list"));
  CHECK_EQ(indents("\\+ Not a list"), std::string("+ Not a list"));
}

TEST_CASE("md_style: code spans hide backticks, content stays literal") {
  CHECK_EQ(styled("run `a*b*c` now"), std::string("run a*b*c now"));
  CHECK_EQ(styled("``a ` b``"), std::string("a ` b"));
  CHECK_EQ(styled("`[x](y)`"), std::string("[x](y)"));
  CHECK_EQ(styled("lone ` tick *it*"), std::string("lone ` tick <i>it</i>"));
  CHECK_EQ(styled("\\`not code`"), std::string("`not code`"));
}

TEST_CASE("md_style: images keep the alt text") {
  CHECK_EQ(styled("see ![a map](m.png) here"), std::string("see a map here"));
  CHECK_EQ(styled("wow!"), std::string("wow!"));
  CHECK_EQ(styled("\\![x](y)"), std::string("!x"));
  CHECK_EQ(styled("\\![x](y) \\*"), std::string("!x *"));
  CHECK_EQ(styled("[a](b)![c](d)"), std::string("ac"));
}

TEST_CASE("md_style: links with a title") {
  CHECK_EQ(styled("[t](http://x \"A title\")"), std::string("t"));
  CHECK_EQ(styled("[t](http://x 'A title')."), std::string("t."));
  CHECK_EQ(styled("[t](http://x \"open)"), std::string("[t](http://x \"open)"));
}

TEST_CASE("md_style: raw control bytes in the source are neutralised") {
  CHECK_EQ(styled("a\x01" "b"), std::string("ab"));
}

TEST_CASE("md_style: every resolved paragraph is balanced") {
  const char* samples[] = {
    "**a *b** c*", "***x** y* z", "*a **b c", "** * ** *** *", "*'*x*'*",
    "**a**b**c**", "a***b***c", "*a*b*c*d*",
  };
  for (const char* s : samples) {
    std::string buf(s);
    std::vector<MdDelim> scratch(kMdMaxDelims);
    mdResolveUnit(&buf[0], buf.size(), true, scratch.data(), scratch.size());
    MdStyleState st;
    mdAdvanceStyle(buf.data(), buf.size(), &st);
    CHECK_EQ((int)st.bold, 0);
    CHECK_EQ((int)st.italic, 0);
  }
}

// ---------------------------------------------------------------------------
//  Walker
// ---------------------------------------------------------------------------
TEST_CASE("md_style: walker carries state across split lines") {
  const char line1[] = {'a', ' ', kMdItalicOn, 'b', 0};
  const char line2[] = {'c', kMdItalicOff, ' ', 'd', 0};
  MdStyleState st;
  std::vector<std::pair<std::string, bool>> runs;
  auto collect = [&](const char* seg, int len, bool, bool italic) {
    runs.push_back({std::string(seg, (size_t)len), italic});
  };
  forEachMdStyleRun(line1, collect, &st);
  CHECK(st.isItalic());
  forEachMdStyleRun(line2, collect, &st);
  CHECK(!st.isItalic());
  REQUIRE(runs.size() == 4u);
  CHECK(!runs[0].second);
  CHECK(runs[1].second);
  CHECK(runs[2].second);  // "c" continues the span on the next visual line
  CHECK(!runs[3].second);
}

TEST_CASE("md_style: mdStripControls") {
  const char src[] = {'a', kMdBoldOn, 'b', kMdHidden, kMdBoldOff, 'c'};
  char out[8];
  size_t n = mdStripControls(src, sizeof(src), out);
  CHECK_EQ(std::string(out, n), std::string("abc"));
  const char list[] = {kMdIndent, '+', kMdListItem, 'x'};
  n = mdStripControls(list, sizeof(list), out);
  CHECK_EQ(std::string(out, n), std::string(" + x"));
}

// ---------------------------------------------------------------------------
//  MdReadStream
// ---------------------------------------------------------------------------
TEST_CASE("md_stream: resolves per paragraph and keeps offsets") {
  const char* src = "# Head\n*it* and **open\nnext **b**\n";
  auto paras = styledDoc(src);
  REQUIRE(paras.size() >= 3u);
  CHECK_EQ(paras[0], std::string("<b>Head</b>"));
  CHECK_EQ(paras[1], std::string("<i>it</i> and open"));
  CHECK_EQ(paras[2], std::string("next <b>b</b>"));

  StringReadStream in(src);
  MdReadStream md(in);
  CHECK_EQ(md.size(), strlen(src));
}

TEST_CASE("md_stream: styleAt matches a sequential read at every offset") {
  const char* src = "plain *it is **very** long* tail\n\n## a *heading*\n**x** *y*\n";
  StringReadStream seqIn(src);
  MdReadStream seq(seqIn);
  seq.seek(0);
  MdStyleState st;
  for (uint32_t pos = 0; seq.available(); pos++) {
    StringReadStream rndIn(src);
    MdReadStream rnd(rndIn);
    MdStyleState got = rnd.styleAt(pos);
    CHECK_EQ((int)got.bold, (int)st.bold);
    CHECK_EQ((int)got.italic, (int)st.italic);
    CHECK_EQ(got.heading, st.heading);
    rnd.seek(pos);
    int want = seq.read();
    CHECK_EQ(rnd.read(), want);
    if (want == '\n') st = MdStyleState{};
    else if (mdIsControl((char)want)) mdApplyControl((char)want, st);
  }
}

TEST_CASE("md_stream: paragraphs longer than a unit are sliced from the paragraph start") {
  // `*` pairs straddling the slice boundary are resolved per slice; the
  // point is that every entry offset sees the same slices.
  std::string src = "intro\n";
  for (int i = 0; i < 700; i++) src += "*ab* cd ";
  src += "\nend *x*\n";
  String s(src.c_str());
  StringReadStream seqIn(s);
  MdReadStream seq(seqIn);
  seq.seek(0);
  std::string all;
  while (seq.available()) all += (char)seq.read();
  CHECK_EQ(all.size(), src.size());
  const uint32_t probes[] = {6, 7, 4000, 4101, 4102, 4103, 5000, (uint32_t)src.size() - 3};
  for (uint32_t p : probes) {
    StringReadStream rndIn(s);
    MdReadStream rnd(rndIn);
    rnd.seek(p);
    for (uint32_t k = p; k < p + 16 && k < all.size(); k++) CHECK_EQ(rnd.read(), (int)(uint8_t)all[k]);
  }
}

TEST_CASE("md_stream: bookmark labels read resolved text") {
  StringReadStream raw("*Please, Dad*, **she found herself praying.");
  MdReadStream md(raw);
  CHECK_EQ(readBookmarkLabelAtOffset(md, 0, 4), String("Please, Dad, she found herself - p. 5"));
}
