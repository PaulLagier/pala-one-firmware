#include "src/lang/lang.h"
#include "src/web/repack.h"

#include <ArduinoJson.h>
#include <cstring>

#include "src/config.h"
#include "src/state.h"
#include "src/hal/file_stream.h"
#include "src/hal/packed_file_stream.h"
#include "src/pure/paths.h"
#include "src/storage/book_metadata.h"
#include "src/storage/fs_util.h"
#include "src/storage/library.h"
#include "src/web/api.h"

// ============================================================================
//  POST /api/books/repack?path=<book>   (multipart, one file field)
//
//  Replaces an uncompressed .txt/.md book with the PBT1 container the
//  browser packed from its exact bytes. The upload is staged next to the
//  book, decoded in full and compared byte for byte with the original, so
//  every saved offset (progress, bookmarks, page cache) stays valid. Only
//  then is it renamed into place, the metadata migrated and the original
//  removed. Any failure before that deletes the staged file alone.
// ============================================================================
namespace {
struct Repack {
  File   tmpFile;
  String tmpPath;
  String source;
  String target;
  size_t maxBytes = 0;
  bool   ok = false;
  int    status = 400;
  String error;
  const char *code = nullptr;
};

Repack s_repack;

void fail(int status, const String &error, const char *code) {
  if (s_repack.error.length())
    return;
  s_repack.status = status;
  s_repack.error = error;
  s_repack.code = code;
}

void discardStaged() {
  if (s_repack.tmpFile)
    s_repack.tmpFile.close();
  if (s_repack.tmpPath.length() && FS.exists(s_repack.tmpPath))
    FS.remove(s_repack.tmpPath);
  s_repack.tmpPath = "";
}

// `.txt` -> `.pbt`, `.md` -> `.md.pbt`. When the longer extension would
// overflow BookInfo::path the stem loses whole UTF-8 characters.
String packedPathFor(const String &source) {
  const bool markdown = source.endsWith(".md");
  if (!markdown && !source.endsWith(".txt"))
    return String();
  const char *ext = markdown ? ".md.pbt" : ".pbt";
  const size_t extLen = markdown ? 7 : 4;
  const int slash = source.lastIndexOf('/');
  String dir = source.substring(0, slash + 1);
  String stem = stripTxtExt(source.substring(slash + 1));
  while (stem.length() && dir.length() + stem.length() + extLen >= (size_t)MAX_FILE_NAME) {
    size_t cut = stem.length() - 1;
    while (cut > 0 && (uint8_t(stem[cut]) & 0xC0) == 0x80)
      cut--;
    stem.remove(cut);
  }
  while (stem.length() && strchr(" ._-", stem[stem.length() - 1]))
    stem.remove(stem.length() - 1);
  if (!stem.length())
    return String();
  return dir + stem + ext;
}

// True when `packed` is a sound PBT1 container whose text is exactly the
// bytes of `plain`.
bool packedMatches(const String &packedPath, const String &plainPath) {
  File staged = FS.open(packedPath, "r");
  if (!staged)
    return false;
  bool ok = validatePackedBook(staged) && staged.seek(0);
  File original = ok ? FS.open(plainPath, "r") : File();
  if (ok && original) {
    PalaPacked::Stream<File> packed(staged, inflateBookBlock);
    BufferedFileReadStream text(original);
    ok = packed.valid() && packed.size() == text.size();
    for (size_t n = 0; ok && n < packed.size(); ++n)
      ok = packed.read() == text.read();
    ok = ok && packed.valid();
  } else {
    ok = false;
  }
  if (original)
    original.close();
  staged.close();
  return ok;
}

void startRepack() {
  resetBookRepack();
  loadBooks();
  int id = server.hasArg("path") ? bookIndexForPath(server.arg("path"))
           : server.hasArg("id") ? server.arg("id").toInt()
                                 : -1;
  if (id < 0 || id >= g_library.bookCount)
    return fail(404, D_WEB_ERR_BAD_BOOK, "not_found");
  s_repack.source = String(g_library.books[id].path);
  s_repack.target = packedPathFor(s_repack.source);
  if (!s_repack.target.length()) {
    if (s_repack.source.endsWith(".pbt"))
      return fail(409, D_WEB_ERR_BAD_FORMAT, "already_packed");
    char msg[192];
    snprintf(msg, sizeof(msg), D_WEB_ERR_FILE_NAME_TOO_LONG, MAX_FILE_NAME - 1, s_repack.source.c_str());
    return fail(400, msg, "name_too_long");
  }
  if (FS.exists(s_repack.target))
    return fail(409, D_WEB_ERR_DEST_EXISTS, "exists");
  const size_t freeBytes = fsFreeBytesSafe();
  if (freeBytes < 8192)
    return fail(507, D_WEB_ERR_NOT_ENOUGH_SPACE, "no_space");
  s_repack.maxBytes = min(freeBytes - 4096, (size_t)PalaPacked::MaximumPhysicalSize);

  // A short fixed name keeps the staged file inside LittleFS name limits
  // and out of the catalog, which lists book extensions only.
  s_repack.tmpPath = s_repack.source.substring(0, s_repack.source.lastIndexOf('/') + 1) + ".repack.tmp";
  if (FS.exists(s_repack.tmpPath))
    FS.remove(s_repack.tmpPath);
  s_repack.tmpFile = FS.open(s_repack.tmpPath, "w");
  if (!s_repack.tmpFile) {
    s_repack.tmpPath = "";
    fail(500, D_WEB_ERR_CANT_CREATE_TEMP_BOOK, "temp");
  }
}

void writeRepack(HTTPUpload &up) {
  if (s_repack.error.length() || !s_repack.tmpFile || !up.currentSize)
    return;
  if (s_repack.tmpFile.size() + up.currentSize > s_repack.maxBytes ||
      s_repack.tmpFile.write(up.buf, up.currentSize) != up.currentSize) {
    fail(507, D_WEB_ERR_WRITE_FAILED, "write");
    discardStaged();
  }
}

void finishRepack() {
  if (!s_repack.tmpFile) {
    fail(400, D_WEB_UPLOAD_ERR_FALLBACK, "upload");
    return discardStaged();
  }
  s_repack.tmpFile.close();
  if (s_repack.error.length())
    return discardStaged();
  if (!FS.exists(s_repack.source)) {
    fail(404, D_WEB_ERR_NOT_FOUND, "not_found");
    return discardStaged();
  }
  if (!packedMatches(s_repack.tmpPath, s_repack.source)) {
    fail(422, D_WEB_ERR_FINALIZE_UPLOAD, "mismatch");
    return discardStaged();
  }
  // LittleFS rename replaces an existing file: check again right before.
  if (FS.exists(s_repack.target)) {
    fail(409, D_WEB_ERR_DEST_EXISTS, "exists");
    return discardStaged();
  }
  if (!FS.rename(s_repack.tmpPath, s_repack.target)) {
    fail(500, D_WEB_ERR_FINALIZE_UPLOAD, "rename");
    return discardStaged();
  }
  s_repack.tmpPath = "";
  // The text is byte-identical, so the page cache moves with the rest.
  migrateBookMetadata(s_repack.source, s_repack.target);
  FS.remove(s_repack.source);
  loadBooks();
  s_repack.ok = true;
}

void handleRepackStream() {
  markWebActivity();
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START)
    startRepack();
  else if (up.status == UPLOAD_FILE_WRITE)
    writeRepack(up);
  else if (up.status == UPLOAD_FILE_END)
    finishRepack();
  else if (up.status == UPLOAD_FILE_ABORTED) {
    fail(400, D_WEB_ERR_UPLOAD_ABORTED, "aborted");
    discardStaged();
  }
}

void handleRepackDone() {
  if (!s_repack.ok) {
    sendJsonError(s_repack.error.length() ? s_repack.status : 400,
                  s_repack.error.length() ? s_repack.error : String(D_WEB_UPLOAD_ERR_FALLBACK),
                  s_repack.code ? s_repack.code : "upload");
    resetBookRepack();
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["from"] = s_repack.source.c_str();
  doc["path"] = s_repack.target.c_str();
  doc["id"] = bookIndexForPath(s_repack.target);
  File f = FS.open(s_repack.target, "r");
  doc["size"] = f ? (uint32_t)f.size() : 0u;
  if (f)
    f.close();
  sendJson(200, doc);
  resetBookRepack();
}
} // namespace

void resetBookRepack() {
  discardStaged();
  s_repack = Repack{};
}

void registerRepackRoutes() {
  server.on("/api/books/repack", HTTP_POST, handleRepackDone, handleRepackStream);
}
