#pragma once
#include <cstring>
#include "src/pure/arduino_compat.h"
struct TestBook { char path[96]; };
struct TestCatalog { int bookCount=0; TestBook books[8]{}; };
extern TestCatalog g_library;
inline void loadBooks() {}
inline int bookIndexForPath(const String& path) {
  for(int i=0;i<g_library.bookCount;++i) if(path==g_library.books[i].path) return i;
  return -1;
}
