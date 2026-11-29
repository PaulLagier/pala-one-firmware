#ifndef PALA_WEB_LIBRARY_OPS_H
#define PALA_WEB_LIBRARY_OPS_H

#include "src/pure/arduino_compat.h"

// Library mutations shared by the classic form handlers and the JSON API.
// Each returns the HTTP status the caller should report plus a localized
// error message; on success `path` holds the affected book or folder path.
struct WebOp {
  int status = 200;
  String error;
  String path;
  bool ok() const { return status < 300; }
};

WebOp createLibraryFolder(const String &rawFolder);
WebOp deleteLibraryFolder(const String &rawFolder);
// Moves the whole folder (books and subfolders); progress and bookmarks follow.
WebOp renameLibraryFolder(const String &rawFrom, const String &rawTo);
WebOp deleteLibraryBook(int id);
WebOp moveLibraryBook(int id, const String &rawFolder);
// Renames the file stem; folder and extension stay, as do progress and bookmarks.
WebOp renameLibraryBook(int id, const String &title);
// `format` is "md" or "txt"; packed books keep compression (.pbt <-> .md.pbt).
WebOp setLibraryBookFormat(int id, const String &format);
// `page` is 1-based, as shown to users.
WebOp jumpLibraryBookToPage(int id, int page);
WebOp jumpLibraryBookToOffset(int id, long offset);

// Opaque snapshot identity for one bookmark. A bare index could target a
// different entry after another client or the reader removed a bookmark.
String bookmarkDeleteReference(const String &key, int index, uint32_t page, uint32_t offset);
WebOp deleteLibraryBookmark(int book, const String &reference);

bool validBookId(int id);

#endif // PALA_WEB_LIBRARY_OPS_H
