#include "src/web/library_ops.h"

#include "src/config.h"
#include "src/state.h"
#include "src/pure/hashing.h"
#include "src/pure/paths.h"
#include "src/storage/book_metadata.h"
#include "src/storage/fs_util.h"
#include "src/storage/library.h"
#include "src/storage/page_cache.h"
#include "src/storage/preferences_store.h"
#include "src/hal/packed_file_stream.h"
#include "src/ui/reader.h"                // g_bookview, findPageForOffset
#include "src/ui/screens/reader_screen.h" // g_readerScreen
#include "src/ui/text.h"                  // pageOffsetForPage

namespace {
WebOp fail(int status, const String &error) {
  WebOp op;
  op.status = status;
  op.error = error;
  return op;
}
WebOp done(const String &path) {
  WebOp op;
  op.path = path;
  return op;
}
} // namespace

bool validBookId(int id) { return id >= 0 && id < g_library.bookCount; }

WebOp createLibraryFolder(const String &rawFolder) {
  ensureBooksDir();
  String folder = sanitizeFolderInput(rawFolder);
  if (folder.length() == 0)
    return fail(400, D_WEB_ERR_BAD_FOLDER);
  if (g_library.folderCount >= MAX_FOLDERS)
    return fail(409, D_WEB_ERR_FOLDER_LIMIT);
  String fullPath = "/books/" + folder;
  if (!ensureDirRecursive(fullPath))
    return fail(500, D_WEB_ERR_MKDIR_FAILED);
  loadBooks();
  return done(folder);
}

WebOp deleteLibraryFolder(const String &rawFolder) {
  String folder = sanitizeFolderInput(rawFolder);
  if (folder.length() == 0)
    return fail(400, D_WEB_ERR_BAD_FOLDER);
  String fullPath = "/books/" + folder;
  if (!FS.exists(fullPath))
    return fail(404, D_WEB_ERR_FOLDER_NOT_FOUND);
  if (!isDirEmpty(fullPath))
    return fail(409, D_WEB_ERR_FOLDER_NOT_EMPTY);
  if (!FS.rmdir(fullPath))
    return fail(500, D_WEB_ERR_DELETE_FAILED);
  loadBooks();
  return done(folder);
}

WebOp renameLibraryFolder(const String &rawFrom, const String &rawTo) {
  String from = sanitizeFolderInput(rawFrom);
  String to = sanitizeFolderInput(rawTo);
  if (from.length() == 0 || to.length() == 0 || to.length() > MAX_FOLDER_PATH)
    return fail(400, D_WEB_ERR_BAD_FOLDER);
  if (to == from)
    return done(to);
  if (to.startsWith(from + "/"))
    return fail(400, D_WEB_ERR_BAD_FOLDER);
  const String fromPath = "/books/" + from;
  const String toPath = "/books/" + to;
  if (!FS.exists(fromPath))
    return fail(404, D_WEB_ERR_FOLDER_NOT_FOUND);
  if (FS.exists(toPath))
    return fail(409, D_WEB_ERR_DEST_EXISTS);

  for (int i = 0; i < g_library.folderCount; ++i) {
    const String rel(g_library.folders[i]);
    if (rel.startsWith(from + "/") && to.length() + rel.length() - from.length() > MAX_FOLDER_PATH)
      return fail(400, D_WEB_ERR_BAD_FOLDER);
  }
  int moved[MAX_BOOKS];
  int movedCount = 0;
  for (int i = 0; i < g_library.bookCount; ++i) {
    const String path(g_library.books[i].path);
    if (!path.startsWith(fromPath + "/"))
      continue;
    const String newPath = toPath + path.substring(fromPath.length());
    if (newPath.length() >= MAX_FILE_NAME) {
      char msg[192];
      snprintf(msg, sizeof(msg), D_WEB_ERR_FILE_NAME_TOO_LONG, MAX_FILE_NAME - 1, newPath.c_str());
      return fail(400, msg);
    }
    moved[movedCount++] = i;
  }

  const String parent = folderParent(to);
  if (parent.length() && !ensureDirRecursive("/books/" + parent))
    return fail(500, D_WEB_ERR_FOLDER_CREATE_FAILED);
  if (!FS.rename(fromPath, toPath))
    return fail(500, D_WEB_ERR_MOVE_FAILED);
  for (int k = 0; k < movedCount; ++k) {
    const String oldPath(g_library.books[moved[k]].path);
    migrateBookMetadata(oldPath, toPath + oldPath.substring(fromPath.length()));
  }
  loadBooks();
  return done(to);
}

WebOp deleteLibraryBook(int id) {
  if (!validBookId(id))
    return fail(400, D_WEB_ERR_BAD_ID);
  // The upload screen owns the session, so no book is open in the reader.
  String path = String(g_library.books[id].path);
  if (FS.exists(path))
    FS.remove(path);
  deleteBookMetadata(path);
  loadBooks();
  return done(path);
}

WebOp moveLibraryBook(int id, const String &rawFolder) {
  if (!validBookId(id))
    return fail(400, D_WEB_ERR_BAD_ID);
  String oldPath = String(g_library.books[id].path);
  String folder = sanitizeFolderInput(rawFolder);
  String destDir = (folder.length() == 0) ? String("/books") : String("/books/") + folder;
  String newPath = destDir + "/" + lastPathComponent(oldPath);
  if (newPath.length() >= MAX_FILE_NAME) {
    char msg[192];
    snprintf(msg, sizeof(msg), D_WEB_ERR_FILE_NAME_TOO_LONG, MAX_FILE_NAME - 1, newPath.c_str());
    return fail(400, msg);
  }
  if (!ensureDirRecursive(destDir))
    return fail(500, D_WEB_ERR_FOLDER_CREATE_FAILED);
  if (newPath == oldPath)
    return done(newPath);
  if (FS.exists(newPath))
    return fail(409, D_WEB_ERR_DEST_EXISTS);
  if (!FS.rename(oldPath, newPath))
    return fail(500, D_WEB_ERR_MOVE_FAILED);
  migrateBookMetadata(oldPath, newPath); // NVS keys + page-cache file
  loadBooks();
  return done(newPath);
}

WebOp renameLibraryBook(int id, const String &rawTitle) {
  if (!validBookId(id))
    return fail(400, D_WEB_ERR_BAD_ID);
  String oldPath = String(g_library.books[id].path);
  String stem = sanitizeBookTitle(rawTitle);
  if (stem.length() == 0)
    return fail(400, D_WEB_ERR_BAD_BOOK);
  String newPath = bookPathWithTitle(oldPath, stem);
  if (newPath.length() == 0) {
    char msg[192];
    snprintf(msg, sizeof(msg), D_WEB_ERR_FILE_NAME_TOO_LONG, MAX_FILE_NAME - 1,
             stem.c_str());
    return fail(400, msg);
  }
  if (newPath == oldPath)
    return done(newPath);
  if (FS.exists(newPath))
    return fail(409, D_WEB_ERR_DEST_EXISTS);
  if (!FS.rename(oldPath, newPath))
    return fail(500, D_WEB_ERR_MOVE_FAILED);
  migrateBookMetadata(oldPath, newPath);
  loadBooks();
  return done(newPath);
}

WebOp setLibraryBookFormat(int id, const String &rawFormat) {
  if (!validBookId(id))
    return fail(400, D_WEB_ERR_BAD_ID);
  String format = rawFormat;
  format.trim();
  const char *ext = format == "md" ? ".md" : format == "txt" ? ".txt" : nullptr;
  if (!ext)
    return fail(400, D_WEB_ERR_BAD_FORMAT);
  String oldPath = String(g_library.books[id].path);
  String newPath = bookPathWithExt(oldPath, ext);
  if (newPath.length() == 0)
    return fail(400, D_WEB_ERR_FORMAT_FAILED);
  if (newPath == oldPath)
    return done(newPath);
  if (FS.exists(newPath))
    return fail(409, D_WEB_ERR_DEST_EXISTS);
  if (!FS.rename(oldPath, newPath))
    return fail(500, D_WEB_ERR_FORMAT_FAILED);
  // Progress + bookmarks follow the path hash. The page cache is dropped
  // rather than migrated: markdown and plain text measure differently.
  deletePageCacheForBook(oldPath);
  migrateBookMetadata(oldPath, newPath);
  loadBooks();
  return done(newPath);
}

WebOp jumpLibraryBookToPage(int id, int page) {
  if (!validBookId(id))
    return fail(400, D_WEB_ERR_BAD_ID);
  if (page < 1)
    page = 1;
  const int zeroBasedPage = page - 1;
  // The page number is a display hint; the byte offset is the canonical
  // position. Resolving it paginates the book at the current font.
  String path = String(g_library.books[id].path);
  String key = prefKeyForBook(path);
  PreferencesStore kv(prefs);
  saveSavedPage(kv, key, zeroBasedPage);
  File f = FS.open(path, "r");
  if (f) {
    uint32_t offset = pageOffsetForPage(f, path, zeroBasedPage);
    f.close();
    saveSavedOffset(kv, key, offset);
  }
  return done(path);
}

WebOp jumpLibraryBookToOffset(int id, long requested) {
  if (!validBookId(id))
    return fail(400, D_WEB_ERR_BAD_ID);
  String path = String(g_library.books[id].path);
  String key = prefKeyForBook(path);
  File f = FS.open(path, "r");
  if (!f)
    return fail(500, D_WEB_ERR_OPEN_FAILED);
  size_t fileSize = bookLogicalSize(f);
  if (requested < 0)
    requested = 0;
  if ((size_t)requested >= fileSize)
    requested = (long)(fileSize > 0 ? fileSize - 1 : 0);

  PreferencesStore kv(prefs);
  saveSavedOffset(kv, key, (uint32_t)requested);
  // An open reader on this book also needs its in-memory cursor moved; a
  // closed book resolves the offset to a page on its next open.
  bool activeOnThisBook = (g_currentScreen == &g_readerScreen) && g_bookview.book.isOpen() &&
                          g_bookview.book.path() == path;
  if (activeOnThisBook) {
    int newPage = findPageForOffset((uint32_t)requested);
    g_bookview.cursor.pageIndex = newPage;
    saveSavedPage(kv, key, newPage);
  }
  f.close();
  return done(path);
}
