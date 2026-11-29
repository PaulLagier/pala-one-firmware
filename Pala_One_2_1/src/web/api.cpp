#include "src/web/api.h"

#include <WiFi.h>
#include <esp_system.h>

#include "src/config.h"
#include "src/state.h"
#include "src/pure/hashing.h"
#include "src/pure/packed_book.h"
#include "src/pure/paths.h"
#include "src/storage/book_metadata.h"
#include "src/storage/factory_reset.h"
#include "src/storage/fs_util.h"
#include "src/storage/library.h"
#include "src/storage/preferences_store.h"
#include "src/ui/screens/upload_screen.h"
#include "src/ui/text.h" // resolveBookmarkOffset, bookmarkLabelAt
#include "src/web/api_backup.h"
#include "src/web/api_settings.h"
#include "src/web/library_ops.h"
#include "src/web/repack.h"
#include "src/web/web_assets.h"
#include "src/build_info.h"

void markWebActivity() {
  notifyWebActivity();
}

void sendJson(int status, const JsonDocument &doc) {
  markWebActivity();
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(status, "application/json; charset=utf-8", out);
}

void sendJsonOk() {
  JsonDocument doc;
  doc["ok"] = true;
  sendJson(200, doc);
}

void sendJsonError(int status, const String &error, const char *code) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = error;
  if (code)
    doc["code"] = code;
  sendJson(status, doc);
}

bool readJsonBody(JsonDocument &doc) {
  if (!server.hasArg("plain")) {
    sendJsonError(400, "missing JSON body", "bad_json");
    return false;
  }
  if (deserializeJson(doc, server.arg("plain")) || !doc.is<JsonObject>()) {
    sendJsonError(400, "invalid JSON body", "bad_json");
    return false;
  }
  return true;
}

namespace {

const char *formatForPath(const String &path) {
  if (path.endsWith(".md.pbt"))
    return "md.pbt";
  if (path.endsWith(".pbt"))
    return "pbt";
  if (path.endsWith(".md"))
    return "md";
  return "txt";
}

// Books are addressed by path; the catalog index is accepted as a fallback
// but can name a different book after another client changed the library.
int bookFromBody(JsonVariantConst body) {
  if (body["path"].is<const char *>())
    return bookIndexForPath(String(body["path"].as<const char *>()));
  return body["id"] | -1;
}

void sendOp(const WebOp &op) {
  if (!op.ok()) {
    sendJsonError(op.status, op.error);
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["path"] = op.path;
  sendJson(200, doc);
}

void handleSpaShell() {
  markWebActivity();
  const auto &item = WebAssets::get(WebAssets::Id::SpaHtml);
  // The shell names content-hashed assets, so it must revalidate after OTA.
  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("Vary", "Accept-Encoding");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  if (server.header("Accept-Encoding").indexOf("gzip") >= 0) {
    server.sendHeader("Content-Encoding", "gzip");
    server.send_P(200, item.mime, reinterpret_cast<const char *>(item.gzip), item.gzipSize);
  } else {
    server.send_P(200, item.mime, item.text, item.rawSize);
  }
}

void fillStatus(JsonObject out) {
  out["firmware"] = BuildInfo::kFirmwareVersion;
  out["build"] = BuildInfo::kGitHash;
  out["language"] = Language::currentCode();
  JsonArray languages = out["languages"].to<JsonArray>();
  for (size_t i = 0; i < Language::count(); ++i) {
    JsonObject lang = languages.add<JsonObject>();
    lang["code"] = Language::codeAt(i);
    lang["name"] = Language::nameAt(i);
  }
  JsonObject storage = out["storage"].to<JsonObject>();
  storage["total"] = fsTotalBytesSafe();
  storage["used"] = fsUsedBytesSafe();
  storage["free"] = fsFreeBytesSafe();
  JsonObject library = out["library"].to<JsonObject>();
  library["books"] = g_library.bookCount;
  library["folders"] = g_library.folderCount;
  JsonObject limits = out["limits"].to<JsonObject>();
  limits["books"] = MAX_BOOKS;
  limits["folders"] = MAX_FOLDERS;
  limits["folderPath"] = MAX_FOLDER_PATH;
  limits["fileName"] = MAX_FILE_NAME;
  limits["uploadName"] = MAX_UPLOAD_FILE_NAME;
  limits["packedText"] = PalaPacked::MaximumSize;
  limits["bookmarks"] = MAX_BOOKMARKS;
  JsonObject network = out["network"].to<JsonObject>();
  const wifi_mode_t mode = WiFi.getMode();
  const bool station = mode == WIFI_STA;
  const bool accessPoint = mode == WIFI_AP || mode == WIFI_AP_STA;
  network["mode"] = station ? "sta" : accessPoint ? "ap" : "off";
  if (station) {
    network["ssid"] = WiFi.SSID();
    network["ip"] = WiFi.localIP().toString();
  } else if (accessPoint) {
    network["ip"] = WiFi.softAPIP().toString();
  }
  out["uptimeMs"] = millis();
  out["freeHeap"] = ESP.getFreeHeap();
}

void fillLibrary(JsonObject out) {
  JsonArray folders = out["folders"].to<JsonArray>();
  for (int i = 0; i < g_library.folderCount; ++i) {
    JsonObject folder = folders.add<JsonObject>();
    folder["path"] = g_library.folders[i];
    folder["name"] = prettyRelativeLabel(String(g_library.folders[i]));
  }
  PreferencesStore kv(prefs);
  JsonArray books = out["books"].to<JsonArray>();
  for (int i = 0; i < g_library.bookCount; ++i) {
    const BookInfo &info = g_library.books[i];
    const String path(info.path);
    const String key = prefKeyForBook(path);
    JsonObject book = books.add<JsonObject>();
    book["id"] = i;
    book["path"] = path;
    book["name"] = info.name;
    book["folder"] = info.folder;
    book["format"] = formatForPath(path);
    book["size"] = info.size;
    int page = loadSavedPage(kv, key) + 1;
    book["page"] = page < 1 ? 1 : page;
    book["offset"] = loadSavedOffset(kv, key);
  }
}

void handleStatus() {
  JsonDocument doc;
  doc["ok"] = true;
  fillStatus(doc.as<JsonObject>());
  sendJson(200, doc);
}

void handleLibrary() {
  JsonDocument doc;
  doc["ok"] = true;
  fillLibrary(doc.as<JsonObject>());
  sendJson(200, doc);
}

void handleBootstrap() {
  JsonDocument doc;
  doc["ok"] = true;
  fillStatus(doc["status"].to<JsonObject>());
  fillLibrary(doc["library"].to<JsonObject>());
  sendJson(200, doc);
}

void handleCreateFolder() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  sendOp(createLibraryFolder(String(body["folder"] | "")));
}

void handleDeleteFolder() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  sendOp(deleteLibraryFolder(String(body["folder"] | "")));
}

void handleRenameFolder() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  sendOp(renameLibraryFolder(String(body["folder"] | ""), String(body["to"] | "")));
}

void handleMoveBook() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  sendOp(moveLibraryBook(bookFromBody(body), String(body["folder"] | "")));
}

void handleDeleteBook() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  sendOp(deleteLibraryBook(bookFromBody(body)));
}

void handleRenameBook() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  sendOp(renameLibraryBook(bookFromBody(body), String(body["title"] | "")));
}

void handleBookFormat() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  sendOp(setLibraryBookFormat(bookFromBody(body), String(body["format"] | "")));
}

void handleBookJump() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  const int id = bookFromBody(body);
  if (body["offset"].is<long>())
    sendOp(jumpLibraryBookToOffset(id, body["offset"].as<long>()));
  else if (body["page"].is<int>())
    sendOp(jumpLibraryBookToPage(id, body["page"].as<int>()));
  else
    sendJsonError(400, D_WEB_ERR_MISSING_ID_PAGE, "missing_position");
}

void handleBookmarks() {
  JsonDocument doc;
  doc["ok"] = true;
  JsonArray books = doc["books"].to<JsonArray>();
  for (int i = 0; i < g_library.bookCount; ++i) {
    const String path(g_library.books[i].path);
    const String key = prefKeyForBook(path);
    uint32_t pages[MAX_BOOKMARKS];
    uint32_t offsets[MAX_BOOKMARKS];
    const uint8_t count = loadBookmarksForKey(key, pages, offsets);
    if (count == 0)
      continue;
    JsonObject book = books.add<JsonObject>();
    book["id"] = i;
    book["path"] = path;
    book["name"] = g_library.books[i].name;
    JsonArray marks = book["bookmarks"].to<JsonArray>();
    File f = FS.open(path, "r");
    for (int j = 0; j < count; ++j) {
      const uint32_t offset = resolveBookmarkOffset(path, pages[j], offsets[j]);
      JsonObject mark = marks.add<JsonObject>();
      mark["index"] = j;
      mark["page"] = pages[j] + 1;
      mark["offset"] = offset;
      mark["ref"] = bookmarkDeleteReference(key, j, pages[j], offsets[j]);
      if (f)
        mark["label"] = bookmarkLabelAt(f, path, offset, (int)pages[j]);
    }
    if (f)
      f.close();
  }
  sendJson(200, doc);
}

void handleDeleteBookmark() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  sendOp(deleteLibraryBookmark(bookFromBody(body), String(body["ref"] | "")));
}

void handleReset() {
  JsonDocument body;
  if (!readJsonBody(body))
    return;
  if (!(body["confirm"].is<bool>() && body["confirm"].as<bool>())) {
    sendJsonError(400, D_WEB_RESET_WARNING, "confirm_required");
    return;
  }
  if (factoryResetConfirmed() != FactoryResetResult::Success) {
    sendJsonError(500, D_WEB_RESET_FAILURE_DESC, "reset_failed");
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["restarting"] = true;
  server.sendHeader("Connection", "close");
  sendJson(200, doc);
  // Give the network task time to transmit; no application loop runs here,
  // so stale RAM settings cannot repopulate the wiped NVS namespace.
  delay(1000);
  esp_restart();
}

} // namespace

void registerApiRoutes() {
  // The ESP32 server keeps only request headers it was told to collect.
  static const char *kHeaders[] = {"Accept-Encoding"};
  server.collectHeaders(kHeaders, 1);
  server.on("/", HTTP_GET, handleSpaShell);
  server.on("/api/bootstrap", HTTP_GET, handleBootstrap);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/library", HTTP_GET, handleLibrary);
  server.on("/api/folders", HTTP_POST, handleCreateFolder);
  server.on("/api/folders/delete", HTTP_POST, handleDeleteFolder);
  server.on("/api/folders/rename", HTTP_POST, handleRenameFolder);
  server.on("/api/books/move", HTTP_POST, handleMoveBook);
  server.on("/api/books/delete", HTTP_POST, handleDeleteBook);
  server.on("/api/books/rename", HTTP_POST, handleRenameBook);
  server.on("/api/books/format", HTTP_POST, handleBookFormat);
  server.on("/api/books/jump", HTTP_POST, handleBookJump);
  server.on("/api/bookmarks", HTTP_GET, handleBookmarks);
  server.on("/api/bookmarks/delete", HTTP_POST, handleDeleteBookmark);
  server.on("/api/reset", HTTP_POST, handleReset);
  registerBackupApiRoutes();
  registerRepackRoutes();
  registerSettingsApiRoutes();
}
