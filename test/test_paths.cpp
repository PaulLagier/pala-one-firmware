#include "test_framework.h"
#include "pure/paths.h"
#include "config.h"

TEST_CASE("stripTxtExt removes supported book extensions") {
  CHECK(stripTxtExt("book.txt") == "book");
  CHECK(stripTxtExt("book.md") == "book");
  CHECK(stripTxtExt("book.pbt") == "book");
  CHECK(stripTxtExt("book.md.pbt") == "book");
  CHECK(stripTxtExt("book") == "book");
  CHECK(stripTxtExt("book.TXT") == "book.TXT");  // case-sensitive
  CHECK(stripTxtExt("book.MD") == "book.MD");
  CHECK(stripTxtExt(".txt") == "");
  CHECK(stripTxtExt(".md") == "");
  CHECK(stripTxtExt(".md.pbt") == "");
  CHECK(stripTxtExt("") == "");
}

TEST_CASE("isBookFilename accepts .txt, .md, .pbt, and .md.pbt") {
  CHECK(isBookFilename("a.txt"));
  CHECK(isBookFilename("a.md"));
  CHECK(isBookFilename("a.pbt"));
  CHECK(isBookFilename("a.md.pbt"));
  CHECK(isBookFilename("/books/a.txt"));
  CHECK(isBookFilename("/books/a.md"));
  CHECK(isBookFilename("/books/a.md.pbt"));
  CHECK(!isBookFilename("a.bin"));
  CHECK(!isBookFilename("a.TXT"));
  CHECK(!isBookFilename("a"));
  CHECK(!isBookFilename(""));
}

TEST_CASE("isMarkdownBookPath accepts .md and .md.pbt") {
  CHECK(isMarkdownBookPath("notes.md"));
  CHECK(isMarkdownBookPath("/books/notes.md"));
  CHECK(isMarkdownBookPath("notes.md.pbt"));
  CHECK(isMarkdownBookPath("/books/notes.md.pbt"));
  CHECK(!isMarkdownBookPath("notes.txt"));
  CHECK(!isMarkdownBookPath("/books/notes.txt"));
  CHECK(!isMarkdownBookPath("notes.pbt"));
  CHECK(!isMarkdownBookPath("notes"));
  CHECK(!isMarkdownBookPath("notes.MD"));
  CHECK(!isMarkdownBookPath("notes.MD.pbt"));
}

TEST_CASE("bookPathWithExt swaps .txt/.md and .pbt/.md.pbt") {
  CHECK(bookPathWithExt("/books/a/notes.txt", ".md") == "/books/a/notes.md");
  CHECK(bookPathWithExt("/books/a/notes.md", ".txt") == "/books/a/notes.txt");
  CHECK(bookPathWithExt("/books/notes.md", ".md") == "/books/notes.md");
  CHECK(bookPathWithExt("/books/notes.pbt", ".md") == "/books/notes.md.pbt");
  CHECK(bookPathWithExt("/books/notes.md.pbt", ".txt") == "/books/notes.pbt");
  CHECK(bookPathWithExt("/books/notes.md.pbt", ".md") == "/books/notes.md.pbt");
  CHECK(bookPathWithExt("/books/notes.pbt", ".txt") == "/books/notes.pbt");
  CHECK(bookPathWithExt("/books/notes.pdf", ".md") == "");
  CHECK(bookPathWithExt("/books/notes.txt", ".pbt") == "");
  CHECK(bookPathWithExt("/books/notes.txt", ".pdf") == "");
  CHECK(bookPathWithExt("/books/notes.txt", nullptr) == "");

  String longMd = "/books/";
  while (longMd.length() < MAX_FILE_NAME - 4) longMd += "x";
  longMd += ".md";
  REQUIRE(longMd.length() == MAX_FILE_NAME - 1);
  CHECK(bookPathWithExt(longMd, ".txt") == "");

  String longPbt = "/books/";
  while (longPbt.length() < MAX_FILE_NAME - 5) longPbt += "x";
  longPbt += ".pbt";
  REQUIRE(longPbt.length() == MAX_FILE_NAME - 1);
  CHECK(bookPathWithExt(longPbt, ".md") == "");
}

TEST_CASE("lastPathComponent") {
  CHECK(lastPathComponent("/books/a.txt") == "a.txt");
  CHECK(lastPathComponent("a.txt") == "a.txt");
  CHECK(lastPathComponent("/a/b/c") == "c");
  CHECK(lastPathComponent("") == "");
  CHECK(lastPathComponent("/") == "");
}

TEST_CASE("folderParent") {
  CHECK(folderParent("a/b/c") == "a/b");
  CHECK(folderParent("a") == "");
  CHECK(folderParent("") == "");
  CHECK(folderParent("a/b") == "a");
}

TEST_CASE("prettyRelativeLabel") {
  CHECK(prettyRelativeLabel("the_great_book.txt") == "the great book");
  CHECK(prettyRelativeLabel("classics/the_iliad.txt") == "classics / the iliad");
  CHECK(prettyRelativeLabel("notes.md") == "notes");
  CHECK(prettyRelativeLabel("classics/notes.md") == "classics / notes");
  CHECK(prettyRelativeLabel("plain") == "plain");
}

TEST_CASE("folderLeafLabel") {
  CHECK(folderLeafLabel("a/b/sci_fi") == "sci fi");
  CHECK(folderLeafLabel("sci_fi") == "sci fi");
}

TEST_CASE("isAllowedFolderByte covers ascii alnum, underscore, dash, space, high bytes") {
  CHECK(isAllowedFolderByte('a'));
  CHECK(isAllowedFolderByte('Z'));
  CHECK(isAllowedFolderByte('0'));
  CHECK(isAllowedFolderByte('_'));
  CHECK(isAllowedFolderByte('-'));
  CHECK(isAllowedFolderByte(' '));
  CHECK(isAllowedFolderByte(0xC3));  // UTF-8 lead byte
  CHECK(!isAllowedFolderByte('/'));
  CHECK(!isAllowedFolderByte('.'));
  CHECK(!isAllowedFolderByte(':'));
  CHECK(!isAllowedFolderByte('\\'));
}

TEST_CASE("sanitizeFolderSegment replaces disallowed bytes") {
  CHECK(sanitizeFolderSegment("hello/world") == "hello_world");
  CHECK(sanitizeFolderSegment("a.b") == "a_b");
  CHECK(sanitizeFolderSegment("   x   ") == "x");
  CHECK(sanitizeFolderSegment("") == "");
}

TEST_CASE("sanitizeFolderInput normalizes separators and drops dot segments") {
  CHECK(sanitizeFolderInput("a/b/c") == "a/b/c");
  CHECK(sanitizeFolderInput("a\\b\\c") == "a/b/c");
  CHECK(sanitizeFolderInput("a/./b") == "a/b");
  CHECK(sanitizeFolderInput("a/../b") == "a/b");
  CHECK(sanitizeFolderInput("///a///b///") == "a/b");
  CHECK(sanitizeFolderInput("") == "");
  CHECK(sanitizeFolderInput(".") == "");
  CHECK(sanitizeFolderInput("..") == "");
}

TEST_CASE("sanitizeUploadedFilename") {
  CHECK(sanitizeUploadedFilename("simple.txt") == "simple.txt");
  CHECK(sanitizeUploadedFilename("notes.md") == "notes.md");
  CHECK(sanitizeUploadedFilename("no_ext") == "no_ext.txt");
  CHECK(sanitizeUploadedFilename("path/to/file.txt") == "file.txt");
  CHECK(sanitizeUploadedFilename("path/to/notes.md") == "notes.md");
  CHECK(sanitizeUploadedFilename("..hidden.txt") == "hidden.txt");
  CHECK(sanitizeUploadedFilename("with..parent.txt") == "withparent.txt");
  CHECK(sanitizeUploadedFilename("weird!@#chars.txt") == "weird!__chars.txt");
  CHECK(sanitizeUploadedFilename("Moby Dick; or, The Whale.txt") == "Moby Dick; or, The Whale.txt");
  // Numeric, punctuation in middle stays as filename
  CHECK(sanitizeUploadedFilename("a1-b2.txt") == "a1-b2.txt");
  CHECK(sanitizeUploadedFilename("a1-b2.md") == "a1-b2.md");
  // Clamps to MAX_UPLOAD_FILE_NAME - 1 (88) so "/books/" + name fits BookInfo::path[96]
  // Empty input falls back to book.txt
  CHECK(sanitizeUploadedFilename("") == "book.txt");
  // Clamp does not split a multi-byte UTF-8 character (é straddles byte 84)
  CHECK(sanitizeUploadedFilename("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\xC3\xA9" "xxxxx.txt") == "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.txt");
  CHECK(sanitizeUploadedFilename("88_chars__________________________________________________________________________88.txt") == "88_chars__________________________________________________________________________88.txt");
  CHECK(sanitizeUploadedFilename("89_chars___________________________________________________________________________89.txt") == "89_chars___________________________________________________________________________8.txt");
  CHECK(sanitizeUploadedFilename("90_chars____________________________________________________________________________90.txt") == "90_chars____________________________________________________________________________.txt");
  CHECK(sanitizeUploadedFilename("93_chars_______________________________________________________________________________93.txt") == "93_chars____________________________________________________________________________.txt");
  // .md keeps its extension when clamped
  CHECK(sanitizeUploadedFilename("90_chars____________________________________________________________________________90.md") == "90_chars____________________________________________________________________________9.md");
}

TEST_CASE("Packed book filenames preserve extension and fit catalog paths") {
  CHECK(stripTxtExt("book.pbt") == "book");
  CHECK(stripTxtExt("book.md.pbt") == "book");
  CHECK(bookLeafLabel("/books/a_book.pbt") == "a book");
  CHECK(bookLeafLabel("/books/a_book.md.pbt") == "a book");
  CHECK(prettyRelativeLabel("folder/a_book.pbt") == "folder / a book");
  CHECK(prettyRelativeLabel("folder/a_book.md.pbt") == "folder / a book");
  CHECK(sanitizeUploadedFilename("../book.pbt") == "book.pbt");
  CHECK(sanitizeUploadedFilename("../book.md.pbt") == "book.md.pbt");
  String longName;
  for (int i = 0; i < 200; ++i) longName += 'a';
  auto clean = sanitizeUploadedFilename(longName + ".pbt");
  CHECK(clean.endsWith(".pbt"));
  CHECK(clean.length() < MAX_UPLOAD_FILE_NAME);
  auto cleanMd = sanitizeUploadedFilename(longName + ".md.pbt");
  CHECK(cleanMd.endsWith(".md.pbt"));
  CHECK(cleanMd.length() < MAX_UPLOAD_FILE_NAME);
}

TEST_CASE("sanitizeBookTitle keeps readable titles and strips book extensions") {
  CHECK(sanitizeBookTitle("Pride and Prejudice") == "Pride and Prejudice");
  CHECK(sanitizeBookTitle("  Mr. Darcy  ") == "Mr. Darcy");
  CHECK(sanitizeBookTitle("Café Müller") == "Café Müller");
  CHECK(sanitizeBookTitle("a/b:c") == "a_b_c");
  CHECK(sanitizeBookTitle("Moby Dick; or, The Whale") == "Moby Dick; or, The Whale");
  CHECK(sanitizeBookTitle("Rock 'n' Roll (Live) & More!") == "Rock 'n' Roll (Live) & More!");
  CHECK(sanitizeBookTitle("say \"hi\" \\ bye") == "say _hi_ _ bye");
  CHECK(sanitizeBookTitle("notes.md") == "notes");
  CHECK(sanitizeBookTitle("notes.md.pbt") == "notes");
  CHECK(sanitizeBookTitle("notes.txt.md ") == "notes");
  CHECK(sanitizeBookTitle("..hidden..") == "hidden");
  CHECK(sanitizeBookTitle("a...b") == "a.b");
  CHECK(sanitizeBookTitle("   ") == "");
  CHECK(sanitizeBookTitle(".md") == "md");
  CHECK(sanitizeBookTitle("") == "");
}

TEST_CASE("bookPathWithTitle keeps folder and extension") {
  CHECK(bookPathWithTitle("/books/a/old.txt", "New") == "/books/a/New.txt");
  CHECK(bookPathWithTitle("/books/old.md", "New Title") == "/books/New Title.md");
  CHECK(bookPathWithTitle("/books/old.pbt", "New") == "/books/New.pbt");
  CHECK(bookPathWithTitle("/books/x/y/old.md.pbt", "New") == "/books/x/y/New.md.pbt");
  CHECK(bookPathWithTitle("/books/old.pdf", "New") == "");
  CHECK(bookPathWithTitle("/books/old.txt", "") == "");

  String stem;
  while (("/books/" + stem + ".md.pbt").length() < MAX_FILE_NAME - 1) stem += "x";
  CHECK(bookPathWithTitle("/books/old.md.pbt", stem).length() == MAX_FILE_NAME - 1);
  CHECK(bookPathWithTitle("/books/old.md.pbt", stem + "x") == "");
}
