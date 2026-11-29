#include "src/web/api_backup.h"

#include "src/config.h"
#include "src/state.h"
#include "src/pure/bookmarks_codec.h"
#include "src/pure/hashing.h"
#include "src/storage/book_metadata.h"
#include "src/storage/library.h"
#include "src/storage/page_cache.h"
#include "src/storage/preferences_store.h"
#include "src/ui/reader.h"                // g_bookview
#include "src/ui/screen.h"
#include "src/ui/screens/reader_screen.h" // g_readerScreen
#include "src/web/api.h"
#include "src/web/api_settings.h"
#include "src/build_info.h"

namespace {

bool validRestoreBookPath(const String &path) {
  return path.startsWith("/books/") && path.length() > 7 &&
         path.length() < (unsigned)MAX_FILE_NAME && path.indexOf("..") < 0;
}

bool validateBackupDocument(JsonObjectConst body, String &errOut, const char *&codeOut) {
  if (!body["schemaVersion"].is<int>() || body["schemaVersion"].as<int>() != 1) {
    errOut = "Unsupported backup schemaVersion";
    codeOut = "backup_version";
    return false;
  }

  if (!body["settings"].isNull()) {
    if (!body["settings"].is<JsonObjectConst>()) {
      errOut = "Invalid backup settings";
      codeOut = "backup_invalid";
      return false;
    }
    if (!validateSettingsObject(body["settings"].as<JsonObjectConst>(), errOut, codeOut)) {
      return false;
    }
  }

  if (!body["lastBook"].isNull()) {
    if (!body["lastBook"].is<const char *>()) {
      errOut = "Invalid lastBook in backup";
      codeOut = "backup_invalid";
      return false;
    }
    String lb = body["lastBook"].as<const char *>();
    if (lb.length() > 0 && !validRestoreBookPath(lb)) {
      errOut = "Invalid lastBook path in backup";
      codeOut = "backup_invalid";
      return false;
    }
  }

  if (!body["books"].isNull()) {
    if (!body["books"].is<JsonArrayConst>()) {
      errOut = "Invalid books list in backup";
      codeOut = "backup_invalid";
      return false;
    }
    for (JsonVariantConst v : body["books"].as<JsonArrayConst>()) {
      if (!v.is<JsonObjectConst>()) {
        errOut = "Invalid book entry in backup";
        codeOut = "backup_invalid";
        return false;
      }
      JsonObjectConst b = v.as<JsonObjectConst>();
      if (!b["path"].is<const char *>() || !validRestoreBookPath(String(b["path"].as<const char *>()))) {
        errOut = "Invalid book path in backup";
        codeOut = "backup_invalid";
        return false;
      }
      if (!b["offset"].isNull()) {
        if (!b["offset"].is<long long>()) {
          errOut = "Invalid book offset in backup";
          codeOut = "backup_invalid";
          return false;
        }
        const long long off = b["offset"].as<long long>();
        if (off < 0 || off > 0x7FFFFFFFLL) {
          errOut = "Invalid book offset in backup";
          codeOut = "backup_invalid";
          return false;
        }
      }
      if (!b["page"].isNull() && (!b["page"].is<int>() || b["page"].as<int>() < 0)) {
        errOut = "Invalid book page in backup";
        codeOut = "backup_invalid";
        return false;
      }
      if (!b["bookmarks"].isNull()) {
        if (!b["bookmarks"].is<JsonArrayConst>()) {
          errOut = "Invalid bookmarks in backup";
          codeOut = "backup_invalid";
          return false;
        }
        JsonArrayConst marks = b["bookmarks"].as<JsonArrayConst>();
        if (marks.size() > MAX_BOOKMARKS) {
          errOut = "Too many bookmarks in backup";
          codeOut = "backup_invalid";
          return false;
        }
        for (JsonVariantConst mv : marks) {
          if (!mv.is<JsonObjectConst>()) {
            errOut = "Invalid bookmark item in backup";
            codeOut = "backup_invalid";
            return false;
          }
          JsonObjectConst m = mv.as<JsonObjectConst>();
          if (!m["page"].is<int>() || m["page"].as<int>() < 0) {
            errOut = "Invalid bookmark page in backup";
            codeOut = "backup_invalid";
            return false;
          }
          if (!m["offset"].isNull()) {
            if (!m["offset"].is<long long>() || m["offset"].as<long long>() < 0 ||
                m["offset"].as<long long>() > 0xFFFFFFFFLL) {
              errOut = "Invalid bookmark offset in backup";
              codeOut = "backup_invalid";
              return false;
            }
          }
        }
      }
    }
  }
  return true;
}

void handleGetBackup() {
  JsonDocument doc;
  doc["schemaVersion"] = 1;
  doc["firmware"] = BuildInfo::kFirmwareVersion;
  fillSettingsObject(doc["settings"].to<JsonObject>(), /*includeWifi=*/false);
  doc["lastBook"] = lastBookPath();

  JsonArray books = doc["books"].to<JsonArray>();
  PreferencesStore kv(prefs);
  for (int i = 0; i < g_library.bookCount; ++i) {
    const String path(g_library.books[i].path);
    const String key = prefKeyForBook(path);
    const uint32_t offset = loadSavedOffset(kv, key);
    const int page = loadSavedPage(kv, key);
    Bookmarks marks;
    const bool bmOk = loadBookmarksChecked(kv, key, marks);
    const uint8_t bmCount = bmOk ? marks.count : 0;

    if (offset == kOffsetUnset && page <= 0 && bmCount == 0) {
      continue;
    }

    JsonObject b = books.add<JsonObject>();
    b["path"] = path;
    if (offset != kOffsetUnset) {
      b["offset"] = offset;
    }
    b["page"] = page;
    if (bmCount > 0) {
      JsonArray arr = b["bookmarks"].to<JsonArray>();
      for (uint8_t j = 0; j < bmCount; ++j) {
        JsonObject m = arr.add<JsonObject>();
        m["page"] = marks.pages[j];
        m["offset"] = marks.offsets[j];
      }
    }
  }

  server.sendHeader("Content-Disposition", "attachment; filename=\"pala-one-backup.json\"");
  sendJson(200, doc);
}

void handlePostRestore() {
  JsonDocument doc;
  if (!readJsonBody(doc))
    return;
  JsonObjectConst body = doc.as<JsonObjectConst>();
  String err;
  const char *code = nullptr;
  if (!validateBackupDocument(body, err, code)) {
    sendJsonError(400, err, code);
    return;
  }

  const bool readerActive = (g_currentScreen == &g_readerScreen) && g_bookview.book.isOpen();
  uint32_t savedByte = 0;
  if (readerActive && g_bookview.pages.contains(g_bookview.cursor.pageIndex))
    savedByte = g_bookview.pages.offsetAt(g_bookview.cursor.pageIndex);

  bool restoredSettings = false;
  bool redraw = false;
  bool layoutChanged = false;
  if (body["settings"].is<JsonObjectConst>()) {
    applySettingsObject(body["settings"].as<JsonObjectConst>(), /*includeWifi=*/false, redraw,
                        layoutChanged);
    restoredSettings = true;
  }

  if (body["lastBook"].is<const char *>()) {
    String lb = body["lastBook"].as<const char *>();
    if (lb.length() == 0) {
      clearLastBookPath();
    } else {
      setLastBookPath(lb);
    }
  }

  int restoredBooks = 0;
  int matchedBooks = 0;
  int restoredBookmarks = 0;
  if (body["books"].is<JsonArrayConst>()) {
    PreferencesStore kv(prefs);
    for (JsonVariantConst v : body["books"].as<JsonArrayConst>()) {
      JsonObjectConst b = v.as<JsonObjectConst>();
      const String path(b["path"].as<const char *>());
      const String key = prefKeyForBook(path);

      if (b["offset"].is<long long>()) {
        saveSavedOffset(kv, key, static_cast<uint32_t>(b["offset"].as<long long>()));
      }
      if (b["page"].is<int>()) {
        saveSavedPage(kv, key, b["page"].as<int>());
      }
      if (b["bookmarks"].is<JsonArrayConst>()) {
        Bookmarks marks;
        marks.count = 0;
        for (JsonVariantConst mv : b["bookmarks"].as<JsonArrayConst>()) {
          if (marks.count >= MAX_BOOKMARKS)
            break;
          JsonObjectConst m = mv.as<JsonObjectConst>();
          marks.pages[marks.count] = static_cast<uint32_t>(m["page"].as<int>());
          marks.offsets[marks.count] =
              m["offset"].is<long long>() ? static_cast<uint32_t>(m["offset"].as<long long>())
                                          : kOffsetUnset;
          ++marks.count;
        }
        if (saveBookmarksChecked(kv, key, marks)) {
          restoredBookmarks += marks.count;
        }
      }
      deletePageCacheForBook(path);
      ++restoredBooks;
      if (bookIndexForPath(path) >= 0) {
        ++matchedBooks;
      }
    }
    redraw = true;
  }

  finalizeSettingsDisplayUpdate(redraw, layoutChanged, savedByte, readerActive);

  JsonDocument out;
  out["ok"] = true;
  out["restoredSettings"] = restoredSettings;
  out["restoredBooks"] = restoredBooks;
  out["matchedBooks"] = matchedBooks;
  out["restoredBookmarks"] = restoredBookmarks;
  sendJson(200, out);
}

} // namespace

void registerBackupApiRoutes() {
  server.on("/api/backup", HTTP_GET, handleGetBackup);
  server.on("/api/restore", HTTP_POST, handlePostRestore);
}
