#pragma once
#include "src/hal/file_stream.h"
inline size_t bookLogicalSize(File& file) { return file.size(); }
class BookReadStream : public BufferedFileReadStream {
public:
  explicit BookReadStream(File& file) : BufferedFileReadStream(file) {}
  bool valid() const { return true; }
};
