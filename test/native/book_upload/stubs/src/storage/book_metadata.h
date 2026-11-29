#pragma once
#include <map>
#include <string>
#include "src/pure/arduino_compat.h"
// Progress, bookmarks and page cache of a book, keyed by its path.
extern std::map<std::string,std::string> g_bookMetadata;
inline void migrateBookMetadata(const String& from,const String& to) {
  auto found=g_bookMetadata.find(from.c_str());
  if(found==g_bookMetadata.end()) return;
  g_bookMetadata[to.c_str()]=found->second; g_bookMetadata.erase(found);
}
