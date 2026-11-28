// Host shim for the firmware's src/state.h: an in-memory File / FS and a
// Preferences stand-in. Only what font.cpp / text.cpp / file_stream.h use.
#ifndef PALA_STATE_H
#define PALA_STATE_H

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "src/config.h"
#include "src/pure/paginator.h"

class File {
public:
  File() = default;
  File(std::shared_ptr<const std::vector<uint8_t>> d, std::string p = "") : d_(std::move(d)), path_(std::move(p)) {}
  const char* path() const { return path_.c_str(); }
  explicit operator bool() const { return (bool)d_; }
  int read() { return (d_ && pos_ < d_->size()) ? (*d_)[pos_++] : -1; }
  int read(uint8_t* buf, size_t n) {
    if (!d_) return -1;
    size_t k = 0;
    while (k < n && pos_ < d_->size()) buf[k++] = (*d_)[pos_++];
    return (int)k;
  }
  bool seek(uint32_t p) {
    if (!d_ || p > d_->size()) return false;
    pos_ = p;
    return true;
  }
  size_t position() const { return pos_; }
  size_t size() const { return d_ ? d_->size() : 0; }
  int available() const { return d_ ? (int)(d_->size() - pos_) : 0; }
  void close() { d_.reset(); pos_ = 0; }

private:
  std::shared_ptr<const std::vector<uint8_t>> d_;
  size_t pos_ = 0;
  std::string path_;
};
inline void delay(unsigned long) {}

// Files are registered by the twin (twinAddFile) and opened by path.
struct TwinFS {
  std::map<std::string, std::shared_ptr<const std::vector<uint8_t>>> files;
  File open(const String& path, const char* /*mode*/ = "r") {
    auto it = files.find(path.c_str());
    return it == files.end() ? File() : File(it->second, it->first);
  }
};
extern TwinFS FS;

struct TwinPrefs {
  std::map<std::string, int> ints;
  int getInt(const char* k, int def) {
    auto it = ints.find(k);
    return it == ints.end() ? def : it->second;
  }
  void putInt(const char* k, int v) { ints[k] = v; }
  bool getBool(const char*, bool def) { return def; }
};
extern TwinPrefs prefs;

#endif
