#include "../config.h"
#include "paths.h"

String stripTxtExt(const String& s) {
  if (s.endsWith(".md.pbt")) return s.substring(0, s.length() - 7);
  if (s.endsWith(".txt") || s.endsWith(".pbt")) return s.substring(0, s.length() - 4);
  if (s.endsWith(".md"))  return s.substring(0, s.length() - 3);
  return s;
}

bool isBookFilename(const String& s) {
  return s.endsWith(".txt") || s.endsWith(".md") || s.endsWith(".pbt");
}

bool isMarkdownBookPath(const String& s) {
  return s.endsWith(".md") || s.endsWith(".md.pbt");
}

String bookPathWithExt(const String& path, const char* ext) {
  if (!ext || !isBookFilename(path)) return String();
  String e(ext);
  if (e != ".txt" && e != ".md") return String();
  const char* targetExt = path.endsWith(".pbt")
      ? (e == ".md" ? ".md.pbt" : ".pbt")
      : e.c_str();
  String out = stripTxtExt(path) + targetExt;
  if (out.length() >= MAX_FILE_NAME) return String();
  return out;
}

bool isAllowedBookNameByte(uint8_t c) {
  if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c >= 128)
    return true;
  switch (c) {
    case '_': case '-': case ' ': case '.':
    case ',': case ';': case '\'': case '!': case '(': case ')': case '&':
      return true;
    default:
      return false;
  }
}

String sanitizeBookTitle(const String& title) {
  String clean;
  clean.reserve(title.length());
  for (size_t i = 0; i < title.length(); i++) {
    uint8_t c = (uint8_t)title[i];
    if (isAllowedBookNameByte(c)) {
      clean += (char)c;
    } else {
      clean += '_';
    }
  }
  while (clean.indexOf("..") >= 0) clean.replace("..", ".");
  for (;;) {
    clean.trim();
    while (clean.startsWith(".")) clean.remove(0, 1);
    while (clean.endsWith(".")) clean.remove(clean.length() - 1);
    String stripped = stripTxtExt(clean);
    if (stripped == clean) break;
    clean = stripped;
  }
  return clean;
}

String bookPathWithTitle(const String& path, const String& stem) {
  if (!isBookFilename(path) || stem.length() == 0) return String();
  String ext = path.substring(stripTxtExt(path).length());
  int slash = path.lastIndexOf('/');
  String out = path.substring(0, slash + 1) + stem + ext;
  if (out.length() >= MAX_FILE_NAME) return String();
  return out;
}

String lastPathComponent(const String& path) {
  int slash = path.lastIndexOf('/');
  return (slash >= 0) ? path.substring(slash + 1) : path;
}

String folderParent(const String& relPath) {
  int slash = relPath.lastIndexOf('/');
  return (slash < 0) ? String("") : relPath.substring(0, slash);
}

String prettyRelativeLabel(const String& relPath) {
  String out;
  out.reserve(relPath.length() + 8);
  for (size_t i = 0; i < relPath.length(); i++) {
    char c = relPath[i];
    if (c == '_') out += ' ';
    else if (c == '/') out += " / ";
    else out += c;
  }
  return stripTxtExt(out);
}

String folderLeafLabel(const String& relPath) {
  String leaf = lastPathComponent(relPath);
  leaf.replace('_', ' ');
  return leaf;
}

String bookLeafLabel(const String& path) {
  String leaf = stripTxtExt(lastPathComponent(path));
  leaf.replace('_', ' ');
  return leaf;
}

bool isAllowedFolderByte(uint8_t c) {
  return ((c >= 'a' && c <= 'z') ||
          (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') ||
          c == '_' || c == '-' || c == ' ' ||
          c >= 128);
}

String sanitizeFolderSegment(const String& segment) {
  String clean;
  clean.reserve(segment.length());
  for (size_t i = 0; i < segment.length(); i++) {
    uint8_t c = (uint8_t)segment[i];
    clean += isAllowedFolderByte(c) ? (char)c : '_';
  }
  clean.trim();
  return clean;
}

String sanitizeFolderInput(const String& raw) {
  String normalized = raw;
  normalized.replace('\\', '/');

  String out;
  int start = 0;
  while (start <= (int)normalized.length()) {
    int slash = normalized.indexOf('/', start);
    String part = (slash >= 0) ? normalized.substring(start, slash)
                               : normalized.substring(start);
    start = (slash >= 0) ? slash + 1 : (int)normalized.length() + 1;

    part.trim();
    if (part.length() == 0 || part == "." || part == "..") continue;
    String clean = sanitizeFolderSegment(part);
    if (clean.length() == 0) continue;
    if (out.length() > 0) out += '/';
    out += clean;
  }
  return out;
}

String sanitizeUploadedFilename(String fname) {
  fname = lastPathComponent(fname);

  String clean;
  clean.reserve(fname.length());
  for (size_t i = 0; i < fname.length(); i++) {
    uint8_t c = (uint8_t)fname[i];
    if (isAllowedBookNameByte(c)) {
      clean += (char)c;
    } else {
      clean += '_';
    }
  }

  clean.replace("..", "");
  while (clean.startsWith(".")) clean.remove(0, 1);
  if (clean.length() == 0) clean = "book.txt";
  if (!isBookFilename(clean)) clean += ".txt";
  if (clean.length() >= MAX_UPLOAD_FILE_NAME) {
    // Keep the base short enough that base + ext stays below
    // MAX_UPLOAD_FILE_NAME, so "/books/" + name fits BookInfo::path[MAX_FILE_NAME].
    String ext = clean.endsWith(".md.pbt") ? ".md.pbt"
               : clean.endsWith(".md")     ? ".md"
               : clean.endsWith(".pbt")    ? ".pbt"
                                           : ".txt";
    int cut = MAX_UPLOAD_FILE_NAME - 1 - ext.length();
    // Don't split a multi-byte UTF-8 character: back off continuation bytes.
    while (cut > 0 && ((uint8_t)clean[cut] & 0xC0) == 0x80) cut--;
    clean = clean.substring(0, cut) + ext;
  }
  return clean;
}
