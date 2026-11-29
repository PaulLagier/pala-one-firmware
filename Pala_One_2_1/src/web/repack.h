#ifndef PALA_WEB_REPACK_H
#define PALA_WEB_REPACK_H

// POST /api/books/repack?path=<book>: swaps an uncompressed .txt/.md book
// for its PBT1 container (.pbt/.md.pbt) in place, keeping folder,
// progress, bookmarks and page cache. See repack.cpp.
void registerRepackRoutes();
// Drops a staged repack upload, if any. resetBookUpload() calls it.
void resetBookRepack();

#endif // PALA_WEB_REPACK_H
