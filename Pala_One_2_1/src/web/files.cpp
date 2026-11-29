#include "src/lang/join.h"
#include "src/web/files.h"

#include <WiFi.h>

#include "src/config.h"
#include "src/state.h"
#include "src/pure/hashing.h"
#include "src/pure/paths.h"
#include "src/storage/book_metadata.h"
#include "src/storage/fs_util.h"
#include "src/storage/library.h"
#include "src/storage/preferences_store.h"
#include "src/hal/packed_file_stream.h"
#include "src/web/chrome.h"
#include "src/web/library_ops.h"

// ============================================================================
//  /classic        — landing page (storage card + upload form)
//  /files          — file/folder browser
//  /download-book  — GET: download original .txt/.md/.pbt bytes as attachment (?id=N)
//  /del            — POST: delete book
//  /mkdir          — POST: create folder
//  /rmdir          — POST: delete (empty) folder
//  /move           — POST: move book to a different folder
//  /set-format     — POST: rename .txt ↔ .md (keeps progress/bookmarks)
//  /jumppage       — POST: set the page that opens next on device
// ============================================================================

static void handleDownloadBook() {
  int id = -1;
  if (server.hasArg("path")) {
    id = bookIndexForPath(server.arg("path"));
    if (id < 0 || id >= g_library.bookCount) {
      server.send(404, "text/plain; charset=utf-8", D_WEB_ERR_NOT_FOUND);
      return;
    }
  } else if (server.hasArg("id")) {
    id = server.arg("id").toInt();
    if (id < 0 || id >= g_library.bookCount) {
      server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_BAD_ID);
      return;
    }
  } else {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_ID);
    return;
  }

  String path = String(g_library.books[id].path);
  File f = FS.open(path, "r");
  if (!f) {
    server.send(404, "text/plain; charset=utf-8", D_WEB_ERR_NOT_FOUND);
    return;
  }

  String filename = lastPathComponent(path);
  const char* contentType = isPackedBook(f)            ? "application/octet-stream"
                            : filename.endsWith(".md") ? "text/markdown; charset=utf-8"
                                                       : "text/plain; charset=utf-8";
  server.setContentLength(f.size());
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Content-Disposition",
                    "attachment; filename=\"" + filename + "\"");
  server.send(200, contentType, "");

  WiFiClient client = server.client();
  uint8_t buf[2048];
  while (f.available() && client.connected()) {
    size_t n = f.read(buf, sizeof(buf));
    if (n > 0 && client.write(buf, n) != n) break;
  }
  f.close();
}

static void handleRoot() {
  String subtitle = D_WEB_HOME_FW_PREFIX;
  subtitle += FW_VERSION;
  subtitle += D_WEB_HOME_MIDDOT_SEP;
  subtitle += String(g_library.bookCount);
  subtitle += D_WEB_HOME_BOOKS_SUFFIX;
  subtitle += D_WEB_HOME_MIDDOT_SEP;
  subtitle += D_WEB_HOME_FREE_LABEL;
  subtitle += humanBytes(fsFreeBytesSafe());
  subtitle += " / ";
  subtitle += humanBytes(fsTotalBytesSafe());

  String out = webPageStart(
    D_WEB_HOME_TITLE,
    subtitle,
    Language::join({"<a href='/files'>", D_WEB_NAV_FILES, "</a><a href='/bookmarks'>", D_WEB_NAV_BOOKMARKS, "</a><a href='/screensavers'>", D_WEB_NAV_SCREENSAVER, "</a><a href='/settings'>", D_WEB_NAV_SETTINGS, "</a><a href='/reset'>", D_WEB_NAV_FACTORY_RESET, "</a>"}).c_str()
  );

  out += storageCardHtml();

  if (fsTotalBytesSafe() == 0 || fsFreeBytesSafe() < 8192) {
    out += Language::join({"<div class='banner-warn'>", D_WEB_HOME_STORAGE_WARN, "</div>"}).c_str();
  }

  out +=
    Language::join({"<div class='card'><h2>", D_WEB_UPLOAD_BOOK_HEADING, "</h2>", "<p class='muted'>", D_WEB_UPLOAD_BOOK_DESC, "</p>", "<form method='POST' action='/upload' enctype='multipart/form-data' accept-charset='UTF-8' style='margin-top:14px'>", "<input type='file' name='file' accept='.txt,.md,.pbt,text/plain,text/markdown,application/octet-stream' required>", "<div class='actions'><button type='submit'>", D_WEB_UPLOAD_BOOK_BUTTON, "</button><a class='btn secondary' href='/files'>", D_WEB_MANAGE_FILES_BUTTON, "</a></div>", "</form></div>"}).c_str();

  out += Language::join({"<div class='card'><h2>", D_WEB_NOTES_HEADING, "</h2><p class='muted'>", D_WEB_NOTES_DESC, "</p></div>"}).c_str();

  out += webPageEnd();
  server.send(200, "text/html; charset=utf-8", out);
}

static void handleFiles() {
  String out = webPageStart(
    D_WEB_FILES_HEADING,
    D_WEB_FILES_SUBTITLE,
    Language::join({"<a href='/'>", D_WEB_NAV_HOME, "</a><a href='/bookmarks'>", D_WEB_NAV_BOOKMARKS, "</a><a href='/screensavers'>", D_WEB_NAV_SCREENSAVER, "</a><a href='/settings'>", D_WEB_NAV_SETTINGS, "</a>"}).c_str(),
    true
  );

  out +=
    Language::join({"<div class='card'><h2>", D_WEB_CREATE_FOLDER_HEADING, "</h2>", "<form method='POST' action='/mkdir' class='stack' accept-charset='UTF-8' style='margin-top:12px'>", "<input type='text' name='folder' placeholder='", D_WEB_CREATE_FOLDER_PLACEHOLDER, "' maxlength='64'>", "<div class='actions'><button type='submit'>", D_WEB_CREATE_FOLDER_BUTTON, "</button><span class='muted'>", D_WEB_CREATE_FOLDER_HINT, "</span></div>", "</form></div>"}).c_str();

  out += Language::join({"<div class='card'><h2>", D_WEB_FOLDERS_HEADING, "</h2>"}).c_str();
  if (g_library.folderCount == 0) {
    out += Language::join({"<p class='muted'>", D_WEB_NO_FOLDERS, "</p>"}).c_str();
  } else {
    out += "<ul class='list'>";
    for (int i = 0; i < g_library.folderCount; i++) {
      out += "<li><div class='row'><div><span class='pill'>";
      out += htmlEscape(prettyRelativeLabel(String(g_library.folders[i])));
      out += "</span></div><div><form method='POST' action='/rmdir' style='display:inline'>";
      out += "<input type='hidden' name='folder' value='";
      out += htmlEscape(g_library.folders[i]);
      out += Language::join({"'><button type='submit' class='btn secondary' onclick=\"return confirm('", D_WEB_CONFIRM_DELETE_FOLDER, "')\">", D_WEB_DELETE_BUTTON, "</button></form></div></div></li>"}).c_str();
    }
    out += "</ul>";
  }
  out += "</div>";

  out += Language::join({"<div class='card'><h2>", D_WEB_LIBRARY_FILES_HEADING, "</h2>"}).c_str();
  if (g_library.bookCount   >= MAX_BOOKS)   out += Language::join({"<p style='color:#b91c1c;font-weight:600'>", D_WEB_LIBRARY_FULL_WARN, "</p>"}).c_str();
  if (g_library.folderCount >= MAX_FOLDERS) out += Language::join({"<p style='color:#b91c1c;font-weight:600'>", D_WEB_FOLDER_LIMIT_WARN, "</p>"}).c_str();

  if (g_library.bookCount == 0) {
    out += Language::join({"<p class='muted'>", D_WEB_NO_BOOKS_UPLOADED, "</p>"}).c_str();
  } else {
    out += "<ul class='list'>";
    for (int i = 0; i < g_library.bookCount; i++) {
      String filePath = String(g_library.books[i].path);
      String folderLabel = g_library.books[i].folder[0] ? prettyRelativeLabel(g_library.books[i].folder) : String(D_WEB_BOOK_ROOT);
      int savedPage = savedPageForBookPath(filePath) + 1;
      if (savedPage < 1) savedPage = 1;

      out += "<li><div class='row'><div><h3>";
      out += htmlEscape(String(g_library.books[i].name));
      out += "</h3><div class='meta'>";
      out += String((int)g_library.books[i].size);
      out += Language::join({D_WEB_BOOK_BYTES_LABEL, D_WEB_BOOK_FOLDER_LABEL}).c_str();
      out += htmlEscape(folderLabel);
      out += isMarkdownBookPath(filePath) ? D_WEB_BOOK_FORMAT_MD : D_WEB_BOOK_FORMAT_TXT;
      out += D_WEB_BOOK_CURRENT_PAGE;
      out += String(savedPage);
      out += "</div>";

      out += "<form method='POST' action='/jumppage' class='stack small' accept-charset='UTF-8' style='margin-top:10px'>";
      out += "<input type='hidden' name='id' value='" + String(i) + "'>";
      out += "<div class='row' style='align-items:end;gap:10px'><div style='flex:1'><input type='text' name='page' value='" + String(savedPage) + Language::join({"' inputmode='numeric' placeholder='", D_WEB_PAGE_PLACEHOLDER, "'></div><div><button type='submit'>", D_WEB_JUMP_BUTTON, "</button></div></div>"}).c_str();
      out += Language::join({"<div class='muted'>", D_WEB_JUMP_HINT, "<br><span class='muted'>", D_WEB_JUMP_HINT2, "</span></div></form>"}).c_str();

      out += "<div class='actions small' style='margin-top:8px'><a class='btn secondary small' href='/read?id=" + String(i) + Language::join({"' style='padding:6px 10px;font-size:13px'>", D_WEB_READ_AND_FIND_LINK, "</a></div>"}).c_str();

      out += "<form method='POST' action='/move' class='stack small' accept-charset='UTF-8' style='margin-top:10px'>";
      out += "<input type='hidden' name='id' value='" + String(i) + "'>";
      out += "<input type='text' name='folder' value='" + htmlEscape(String(g_library.books[i].folder)) + Language::join({"' placeholder='", D_WEB_MOVE_PLACEHOLDER, "' maxlength='64'>"}).c_str();
      out += Language::join({"<div class='actions'><button type='submit'>", D_WEB_MOVE_BUTTON, "</button><span class='muted'>", D_WEB_MOVE_HINT, "</span></div></form></div>"}).c_str();
      out += "<div style='display:flex;flex-direction:column;gap:6px;align-items:flex-end'>";
      out += "<a class='btn secondary' href='/download-book?id=" + String(i) + Language::join({"' download>", D_WEB_DOWNLOAD_BUTTON, "</a>"}).c_str();
      {
        const bool asMd = isMarkdownBookPath(filePath);
        if (bookPathWithExt(filePath, asMd ? ".txt" : ".md").length() > 0) {
          out += "<form method='POST' action='/set-format' style='margin:0'>";
          out += "<input type='hidden' name='id' value='" + String(i) + "'>";
          out += "<input type='hidden' name='format' value='";
          out += asMd ? "txt" : "md";
          out += "'>";
          out += "<button type='submit' class='btn secondary'>";
          out += asMd ? D_WEB_TREAT_AS_TXT_BUTTON : D_WEB_TREAT_AS_MD_BUTTON;
          out += "</button></form>";
        }
      }
      out += "<form method='POST' action='/del' style='margin:0'><input type='hidden' name='id' value='" + String(i) + "'>";
      out += Language::join({"<button type='submit' class='btn secondary' onclick=\"return confirm('", D_WEB_CONFIRM_DELETE_FILE, "')\">", D_WEB_DELETE_BUTTON, "</button></form>"}).c_str();
      out += "</div></div></li>";
    }
    out += "</ul>";
  }

  out += "</div>";

  out += webPageEnd();
  server.send(200, "text/html; charset=utf-8", out);
}

static void redirectToFiles() {
  server.sendHeader("Location", "/files");
  server.send(302, "text/plain", "");
}

static void finish(const WebOp &op) {
  if (op.ok())
    redirectToFiles();
  else
    server.send(op.status, "text/plain; charset=utf-8", op.error);
}

static void handleDelete() {
  if (!server.hasArg("id")) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_ID);
    return;
  }
  finish(deleteLibraryBook(server.arg("id").toInt()));
}

static void handleCreateFolder() {
  if (!server.hasArg("folder")) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_FOLDER);
    return;
  }
  finish(createLibraryFolder(server.arg("folder")));
}

static void handleDeleteFolder() {
  if (!server.hasArg("folder")) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_FOLDER);
    return;
  }
  finish(deleteLibraryFolder(server.arg("folder")));
}

static void handleMoveBook() {
  if (!server.hasArg("id")) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_ID);
    return;
  }
  finish(moveLibraryBook(server.arg("id").toInt(), server.arg("folder")));
}

static void handleSetFormat() {
  if (!server.hasArg("id") || !server.hasArg("format")) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_ID_FORMAT);
    return;
  }
  finish(setLibraryBookFormat(server.arg("id").toInt(), server.arg("format")));
}

static void handleJumpPageWeb() {
  if (!server.hasArg("id") || !server.hasArg("page")) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_ID_PAGE);
    return;
  }
  finish(jumpLibraryBookToPage(server.arg("id").toInt(), server.arg("page").toInt()));
}

void registerFilesRoutes() {
  // `/` belongs to the single-page app (src/web/spa.cpp); the classic
  // landing page stays reachable for browsers without JavaScript.
  server.on("/classic",      HTTP_GET,  handleRoot);
  server.on("/files",        HTTP_GET,  handleFiles);
  server.on("/download-book", HTTP_GET, handleDownloadBook);
  server.on("/del",      HTTP_POST, handleDelete);          // POST: prevents accidental deletion via browser prefetch
  server.on("/mkdir",    HTTP_POST, handleCreateFolder);
  server.on("/rmdir",    HTTP_POST, handleDeleteFolder);    // POST: destructive
  server.on("/move",     HTTP_POST, handleMoveBook);
  server.on("/set-format", HTTP_POST, handleSetFormat);
  server.on("/jumppage", HTTP_POST, handleJumpPageWeb);
}
