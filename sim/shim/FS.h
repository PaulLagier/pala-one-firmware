// Arduino-esp32 `fs::FS` / `fs::File` backed by a directory on the host
// (sim::fsRoot()). Paths are absolute from the LittleFS root, as on the device.
#ifndef SIM_FS_H
#define SIM_FS_H

#include <memory>
#include "Arduino.h"

namespace fs {

enum SeekMode { SeekSet = 0, SeekCur = 1, SeekEnd = 2 };

struct FileImpl;

class File : public Stream {
public:
  File() = default;
  explicit File(std::shared_ptr<FileImpl> p) : p_(std::move(p)) {}

  size_t write(uint8_t c) override;
  size_t write(const uint8_t* buf, size_t n) override;
  using Print::write;
  int available() override;
  int read() override;
  int peek() override;
  void flush() override;
  size_t read(uint8_t* buf, size_t n);
  size_t readBytes(char* buf, size_t n) { return read((uint8_t*)buf, n); }
  bool seek(uint32_t pos, SeekMode mode);
  bool seek(uint32_t pos) { return seek(pos, SeekSet); }
  size_t position() const;
  size_t size() const;
  void close();
  explicit operator bool() const;
  time_t getLastWrite();
  const char* path() const;
  const char* name() const;
  bool isDirectory();
  File openNextFile(const char* mode = "r");
  String getNextFileName();
  void rewindDirectory();

private:
  std::shared_ptr<FileImpl> p_;
};

class FS {
public:
  File open(const char* path, const char* mode = "r", bool create = false);
  File open(const String& path, const char* mode = "r", bool create = false) { return open(path.c_str(), mode, create); }
  bool exists(const char* path);
  bool exists(const String& path) { return exists(path.c_str()); }
  bool remove(const char* path);
  bool remove(const String& path) { return remove(path.c_str()); }
  bool rename(const char* from, const char* to);
  bool rename(const String& from, const String& to) { return rename(from.c_str(), to.c_str()); }
  bool mkdir(const char* path);
  bool mkdir(const String& path) { return mkdir(path.c_str()); }
  bool rmdir(const char* path);
  bool rmdir(const String& path) { return rmdir(path.c_str()); }
};

}  // namespace fs

using fs::File;
using fs::SeekMode;
using fs::SeekSet;
using fs::SeekCur;
using fs::SeekEnd;

#endif
