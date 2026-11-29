#include "src/web/upload.h"

#include <ArduinoJson.h>

#include "src/config.h"
#include "src/state.h"
#include "src/pure/paths.h"
#include "src/pure/text_util.h"
#include "src/storage/fs_util.h"
#include "src/storage/library.h"
#include "src/storage/page_cache.h"
#include "src/web/api.h"
#include "src/web/repack.h"
#include "src/hal/packed_file_stream.h"

// ============================================================================
//  Per-session state. File-static because the route handlers below are the
//  only readers; the screen reaches it only through resetBookUpload().
// ============================================================================
namespace {
struct BookUpload {
  File   tmpFile;
  String tmpPath;
  String pendingUtf8Tail;
  String finalName;
  bool   ok = false;
  int    errorStatus = 400;
  String error;
  size_t maxBytes = 0;
  bool packed = false;
  // Cross-chunk state for streaming compactText() during upload, so a
  // whitespace or newline run that spans a chunk boundary collapses
  // correctly. Reset in UPLOAD_FILE_START. See pure/text_util.h.
  bool   compactLastWasSpace = false;
  int    compactNewlineCount = 0;
};

BookUpload s_book;
}  // namespace

void resetBookUpload() {
  resetBookRepack();
  if (s_book.tmpFile) s_book.tmpFile.close();
  if (s_book.tmpPath.length()) FS.remove(s_book.tmpPath);
  s_book = BookUpload{};
}

// ============================================================================
//  Book upload
//
//  Two handlers: a streaming chunk receiver (`*Stream`) and a final JSON
//  response handler (`*Done`). The stream handler maintains a 4-byte UTF-8
//  tail across chunks so a multibyte codepoint isn't split mid-character;
//  each chunk is normalized + compacted before being written to the temp
//  file. On END, atomic rename into place.
// ============================================================================

static void handleUploadDone() {
  markWebActivity();
  if (!s_book.ok) {
    server.send(s_book.errorStatus, "text/plain; charset=utf-8",
                s_book.error.length()
                  ? s_book.error
                  : String(D_WEB_UPLOAD_ERR_FALLBACK));
    return;
  }

  loadBooks();   // refresh after the stream handler appended the new book

  String finalPath = "/books/" + s_book.finalName;
  size_t storedSize = 0;
  File stored = FS.open(finalPath, "r");
  if (stored) {
    storedSize = stored.size();
    stored.close();
  }

  JsonDocument doc;
  doc["ok"] = true;
  doc["path"] = finalPath.c_str();
  doc["size"] = (uint32_t)storedSize;
  sendJson(200, doc);
}

static void handleUploadBookStream() {
  markWebActivity();
  HTTPUpload& up = server.upload();

  if (up.status == UPLOAD_FILE_START) {
    resetBookUpload();
    s_book.ok = false;
    s_book.error = "";
    s_book.finalName = "";
    s_book.pendingUtf8Tail = "";
    s_book.tmpPath = "";
    s_book.compactLastWasSpace = false;
    s_book.compactNewlineCount = 0;

    loadBooks();   // defensive — protects MAX_BOOKS check from a stale catalog
    if (g_library.bookCount >= MAX_BOOKS) {
      s_book.error = D_WEB_ERR_LIBRARY_FULL;
      return;
    }

    size_t freeBytes = fsFreeBytesSafe();
    if (freeBytes < 8192) {
      s_book.error = D_WEB_ERR_NOT_ENOUGH_SPACE;
      return;
    }
    s_book.maxBytes = freeBytes;

    String clean = sanitizeUploadedFilename(up.filename);
    if (FS.exists("/books/" + clean)) {
      s_book.error = D_WEB_ERR_DEST_EXISTS;
      s_book.errorStatus = 409;
      return;
    }
    s_book.finalName = clean;
    s_book.packed = clean.endsWith(".pbt");
    if (s_book.packed && s_book.maxBytes > PalaPacked::MaximumPhysicalSize)
      s_book.maxBytes = PalaPacked::MaximumPhysicalSize;
    s_book.tmpPath   = "/books/" + clean + ".tmp";

    if (FS.exists(s_book.tmpPath)) FS.remove(s_book.tmpPath);
    s_book.tmpFile = FS.open(s_book.tmpPath, "w");
    if (!s_book.tmpFile) {
      s_book.error = D_WEB_ERR_CANT_CREATE_TEMP_BOOK;
      s_book.tmpPath = "";
    }
  }
  else if (up.status == UPLOAD_FILE_WRITE) {
    if (s_book.error.length() > 0) return;
    if (s_book.tmpFile && up.currentSize > 0) {
      if (s_book.tmpFile.size() + up.currentSize > s_book.maxBytes) {
        s_book.error = D_WEB_ERR_WRITE_FAILED;
        s_book.tmpFile.close();
        if (s_book.tmpPath.length() > 0 && FS.exists(s_book.tmpPath)) FS.remove(s_book.tmpPath);
        return;
      }
      if (s_book.packed) {
        if (s_book.tmpFile.write(up.buf, up.currentSize) != up.currentSize) {
          s_book.error = D_WEB_ERR_WRITE_FAILED;
          s_book.tmpFile.close();
          FS.remove(s_book.tmpPath);
        }
        return;
      }
      String chunk = s_book.pendingUtf8Tail + String(reinterpret_cast<const char*>(up.buf), up.currentSize);
      int len = (int)chunk.length();
      if (len > 4) {
        s_book.pendingUtf8Tail = chunk.substring(len - 4);
        chunk = chunk.substring(0, len - 4);
      } else {
        s_book.pendingUtf8Tail = chunk;
        chunk = "";
      }
      if (chunk.length() > 0) {
        String cleaned = normalizeTypography(chunk);
        cleaned = compactText(cleaned,
                              &s_book.compactLastWasSpace,
                              &s_book.compactNewlineCount,
                              /*trimTail=*/false);
        size_t cleanedLen = cleaned.length();
        size_t wrote = s_book.tmpFile.print(cleaned);
        if (wrote != cleanedLen) {
          // Short write — out of space or FS error. Abort so a truncated
          // file isn't promoted to a finalized book.
          s_book.error = D_WEB_ERR_WRITE_FAILED;
          s_book.tmpFile.close();
          if (s_book.tmpPath.length() > 0
              && FS.exists(s_book.tmpPath)) {
            FS.remove(s_book.tmpPath);
          }
        }
      }
    }
  }
  else if (up.status == UPLOAD_FILE_END) {
    if (s_book.error.length() > 0 && !s_book.tmpFile) return;
    if (s_book.tmpFile) {
      if (s_book.pendingUtf8Tail.length() > 0) {
        String cleaned = normalizeTypography(s_book.pendingUtf8Tail);
        cleaned = compactText(cleaned,
                              &s_book.compactLastWasSpace,
                              &s_book.compactNewlineCount,
                              /*trimTail=*/true);
        size_t cleanedLen = cleaned.length();
        size_t wrote = s_book.tmpFile.print(cleaned);
        if (wrote != cleanedLen && s_book.error.length() == 0) {
          s_book.error = D_WEB_ERR_WRITE_FAILED;
        }
        s_book.pendingUtf8Tail = "";
      }
      s_book.tmpFile.close();
      if (s_book.packed && s_book.error.length() == 0) {
        File staged = FS.open(s_book.tmpPath, "r");
        if (!staged || !validatePackedBook(staged)) s_book.error = D_WEB_ERR_FINALIZE_UPLOAD;
        if (staged) staged.close();
      }

      if (s_book.error.length() > 0) {
        // Short write or earlier error — never promote a truncated tmp file
        // to a finalized book.
        if (s_book.tmpPath.length() > 0
            && FS.exists(s_book.tmpPath)) {
          FS.remove(s_book.tmpPath);
        }
      } else if (s_book.tmpPath.length() > 0 && up.totalSize > 0) {
        String finalPath = s_book.tmpPath.substring(0, s_book.tmpPath.length() - 4);
        // Another transfer may have created the destination since START.
        // LittleFS rename replaces files, so check again before promotion.
        if (FS.exists(finalPath)) {
          FS.remove(s_book.tmpPath);
          s_book.error = D_WEB_ERR_DEST_EXISTS;
          s_book.errorStatus = 409;
        } else if (FS.rename(s_book.tmpPath, finalPath)) {
          deletePageCacheForBook(finalPath);
          s_book.ok = true;
        } else {
          if (FS.exists(s_book.tmpPath)) FS.remove(s_book.tmpPath);
          s_book.error = D_WEB_ERR_FINALIZE_UPLOAD;
        }
      } else {
        if (s_book.tmpPath.length() > 0 && FS.exists(s_book.tmpPath)) FS.remove(s_book.tmpPath);
        s_book.error = D_WEB_ERR_EMPTY_UPLOAD;
      }
      s_book.tmpPath = "";
    } else {
      if (s_book.tmpPath.length() > 0 && FS.exists(s_book.tmpPath)) FS.remove(s_book.tmpPath);
      if (s_book.error.length() == 0) s_book.error = D_WEB_UPLOAD_ERR_FALLBACK;
      s_book.tmpPath = "";
    }
  }
  else if (up.status == UPLOAD_FILE_ABORTED) {
    if (s_book.tmpFile) s_book.tmpFile.close();
    if (s_book.tmpPath.length() > 0 && FS.exists(s_book.tmpPath)) FS.remove(s_book.tmpPath);
    s_book.pendingUtf8Tail = "";
    s_book.tmpPath = "";
    s_book.ok = false;
    s_book.error = D_WEB_ERR_UPLOAD_ABORTED;
  }
}

void registerUploadRoutes() {
  server.on("/upload", HTTP_POST, handleUploadDone, handleUploadBookStream);
}
