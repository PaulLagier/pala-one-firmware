#include "src/web/bookmarks.h"

#include "src/config.h"
#include "src/state.h"
#include "src/pure/hashing.h"
#include "src/pure/paths.h" // stripTxtExt, lastPathComponent
#include "src/storage/book_metadata.h"
#include "src/storage/preferences_store.h"
#include "src/hal/packed_file_stream.h"
#include "src/storage/library.h"
#include "src/ui/text.h" // resolveBookmarkOffset, extractPageText, pageOffsetForPage
#include "src/web/activity.h"
#include "src/web/library_ops.h"

// One book page rendered as plain text — used by the bookmark export
// download. Resolves the stored canonical offset (or legacy page), captures one page's
// worth of lines into a String. Single-caller helper; lives here rather than
// in text.cpp because it's pure web concern (the "Open failed" / "(empty)"
// strings are user-facing for this download flow).
static String readPageTextForWeb(const String &path, int page, uint32_t storedOffset) {
  File f = FS.open(path, "r");
  if (!f)
    return String(D_WEB_BOOKMARK_OPEN_FAILED_DOT);
  uint32_t off = resolveBookmarkOffset(path, uint32_t(page), storedOffset);
  String out;
  out.reserve(900);
  (void)extractPageText(f, off, out);
  f.close();
  out.trim();
  if (out.length() == 0)
    out = D_WEB_BOOKMARK_PAGE_EMPTY;
  return out;
}

static void handleExportBookmarksWeb() {
  markWebActivity();
  if (!server.hasArg("book")) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_BOOK);
    return;
  }

  int b = server.arg("book").toInt();
  if (b < 0 || b >= g_library.bookCount) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_BAD_BOOK);
    return;
  }

  String filePath = String(g_library.books[b].path);
  String key = prefKeyForBook(filePath);
  uint32_t pages[MAX_BOOKMARKS];
  uint32_t offsets[MAX_BOOKMARKS];
  uint8_t count = loadBookmarksForKey(key, pages, offsets);

  if (count == 0) {
    server.send(404, "text/plain; charset=utf-8", D_WEB_NO_BOOKMARKS_THIS_BOOK);
    return;
  }

  File f = FS.open(filePath, "r");
  if (!f) {
    server.send(500, "text/plain; charset=utf-8", D_WEB_BOOKMARKS_OPEN_FAILED_CARD);
    return;
  }

  String exportName = stripTxtExt(lastPathComponent(filePath));
  exportName.replace(' ', '_');
  exportName += "_bookmarks.txt";

  String out;
  out.reserve(8192);

  out += D_WEB_BMEXPORT_BOOK;
  out += stripTxtExt(lastPathComponent(filePath));
  out += "\n";

  out += D_WEB_BMEXPORT_BOOKMARKS;
  out += String(count);
  out += "\n\n";

  for (int i = 0; i < count; i++) {
    int targetPage = (int)pages[i];
    uint32_t pageOff = resolveBookmarkOffset(filePath, uint32_t(targetPage), offsets[i]);
    String label = bookmarkLabelAt(f, filePath, pageOff, targetPage);
    String txt = readPageTextForWeb(filePath, targetPage, offsets[i]);

    out += "==================================================\n";
    out += D_WEB_BMEXPORT_BOOKMARK_LBL;
    out += String(i + 1);
    out += "\n";
    out += label;
    out += "\n";
    out += "--------------------------------------------------\n";
    out += txt;
    out += "\n\n";
  }

  f.close();

  server.sendHeader("Content-Disposition", String("attachment; filename=\"") + exportName + "\"");
  server.send(200, "text/plain; charset=utf-8", out);
}

String bookmarkDeleteReference(const String &key, int index, uint32_t page, uint32_t offset) {
  String reference = String(index);
  reference.reserve(key.length() + 36);
  reference += ".";
  reference += key;
  reference += ".";
  reference += String(page);
  reference += ".";
  reference += String(offset);
  return reference;
}

WebOp deleteLibraryBookmark(int book, const String &reference) {
  WebOp op;
  if (book < 0 || book >= g_library.bookCount) {
    op.status = 400;
    op.error = D_WEB_ERR_BAD_BOOK;
    return op;
  }
  const int idx = reference.toInt();
  String key = prefKeyForBook(String(g_library.books[book].path));
  PreferencesStore store(prefs);
  Bookmarks marks;
  if (!loadBookmarksChecked(store, key, marks)) {
    op.status = 500;
    op.error = D_WEB_ERR_WRITE_FAILED;
    return op;
  }
  if (idx < 0 || idx >= marks.count) {
    op.status = 400;
    op.error = D_WEB_ERR_BAD_IDX;
    return op;
  }
  if (reference != bookmarkDeleteReference(key, idx, marks.pages[idx], marks.offsets[idx])) {
    op.status = 409;
    op.error = D_WEB_ERR_BAD_IDX;
    return op;
  }
  for (int i = idx + 1; i < marks.count; ++i) {
    marks.pages[i - 1] = marks.pages[i];
    marks.offsets[i - 1] = marks.offsets[i];
  }
  --marks.count;
  if (!saveBookmarksChecked(store, key, marks)) {
    op.status = 500;
    op.error = D_WEB_ERR_WRITE_FAILED;
    return op;
  }
  op.path = String(g_library.books[book].path);
  return op;
}

void registerBookmarksRoutes() {
  server.on("/exportbm", HTTP_GET, handleExportBookmarksWeb);
}
