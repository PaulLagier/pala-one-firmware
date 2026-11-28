// fs::FS / fs::File / LittleFS over a host directory.
#include <FS.h>
#include <LittleFS.h>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

fs::LittleFSFS LittleFS;

namespace fs {

static std::string hostPath(const char* p) {
  std::string s = p ? p : "";
  if (s.empty() || s[0] != '/') s = "/" + s;
  while (s.size() > 1 && s.back() == '/') s.pop_back();
  return sim::fsRoot() + s;
}

static bool isDir(const std::string& hp) {
  struct stat st;
  return stat(hp.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

struct FileImpl {
  std::string path;  // LittleFS path, e.g. "/books/a.txt"
  std::string name;  // last component
  FILE* f = nullptr;
  bool dir = false;
  std::vector<std::string> entries;  // directory listing, sorted
  size_t next = 0;

  ~FileImpl() { if (f) fclose(f); }
};

static std::shared_ptr<FileImpl> makeImpl(const std::string& path) {
  auto p = std::make_shared<FileImpl>();
  p->path = path.empty() ? "/" : path;
  size_t slash = p->path.find_last_of('/');
  p->name = slash == std::string::npos ? p->path : p->path.substr(slash + 1);
  return p;
}

// ---- File ----------------------------------------------------------------
size_t File::write(uint8_t c) { return write(&c, 1); }
size_t File::write(const uint8_t* buf, size_t n) {
  if (!p_ || !p_->f) return 0;
  return fwrite(buf, 1, n, p_->f);
}
int File::available() {
  if (!p_ || !p_->f) return 0;
  long pos = ftell(p_->f);
  return (int)(size() - (size_t)pos);
}
int File::read() {
  if (!p_ || !p_->f) return -1;
  int c = fgetc(p_->f);
  return c == EOF ? -1 : c;
}
int File::peek() {
  if (!p_ || !p_->f) return -1;
  int c = fgetc(p_->f);
  if (c == EOF) return -1;
  ungetc(c, p_->f);
  return c;
}
void File::flush() { if (p_ && p_->f) fflush(p_->f); }
size_t File::read(uint8_t* buf, size_t n) {
  if (!p_ || !p_->f) return 0;
  return fread(buf, 1, n, p_->f);
}
bool File::seek(uint32_t pos, SeekMode mode) {
  if (!p_ || !p_->f) return false;
  int whence = mode == SeekCur ? SEEK_CUR : mode == SeekEnd ? SEEK_END : SEEK_SET;
  if (mode == SeekSet && pos > size()) return false;
  return fseek(p_->f, (long)pos, whence) == 0;
}
size_t File::position() const { return (p_ && p_->f) ? (size_t)ftell(p_->f) : 0; }
size_t File::size() const {
  if (!p_ || !p_->f) return 0;
  fflush(p_->f);
  struct stat st;
  return fstat(fileno(p_->f), &st) == 0 ? (size_t)st.st_size : 0;
}
void File::close() { p_.reset(); }
File::operator bool() const { return (bool)p_; }
time_t File::getLastWrite() {
  struct stat st;
  return (p_ && stat(hostPath(p_->path.c_str()).c_str(), &st) == 0) ? st.st_mtime : 0;
}
const char* File::path() const { return p_ ? p_->path.c_str() : nullptr; }
const char* File::name() const { return p_ ? p_->name.c_str() : nullptr; }
bool File::isDirectory() { return p_ && p_->dir; }
File File::openNextFile(const char* mode) {
  if (!p_ || !p_->dir || p_->next >= p_->entries.size()) return File();
  std::string child = (p_->path == "/" ? "" : p_->path) + "/" + p_->entries[p_->next++];
  return LittleFS.open(child.c_str(), mode);
}
String File::getNextFileName() {
  if (!p_ || !p_->dir || p_->next >= p_->entries.size()) return String();
  return String(((p_->path == "/" ? "" : p_->path) + "/" + p_->entries[p_->next++]).c_str());
}
void File::rewindDirectory() { if (p_) p_->next = 0; }

// ---- FS ------------------------------------------------------------------
File FS::open(const char* path, const char* mode, bool create) {
  std::string hp = hostPath(path);
  std::string lp = hp.substr(sim::fsRoot().size());
  if (lp.empty()) lp = "/";
  if (isDir(hp)) {
    auto p = makeImpl(lp);
    p->dir = true;
    if (DIR* d = opendir(hp.c_str())) {
      while (dirent* e = readdir(d)) {
        std::string n = e->d_name;
        if (n == "." || n == ".." || n == ".DS_Store") continue;
        p->entries.push_back(n);
      }
      closedir(d);
    }
    // LittleFS returns entries in on-flash order; sorted is the closest
    // stable stand-in.
    std::sort(p->entries.begin(), p->entries.end());
    return File(p);
  }
  std::string m = mode ? mode : "r";
  if (m[0] == 'r' && access(hp.c_str(), F_OK) != 0) return File();
  if (m[0] != 'r' && create) {
    for (size_t i = sim::fsRoot().size() + 1; i < hp.size(); i++)
      if (hp[i] == '/') ::mkdir(hp.substr(0, i).c_str(), 0755);
  }
  std::string cm = m[0] == 'r' ? (m.find('+') != std::string::npos ? "r+b" : "rb")
                 : m[0] == 'w' ? (m.find('+') != std::string::npos ? "w+b" : "wb")
                               : (m.find('+') != std::string::npos ? "a+b" : "ab");
  FILE* f = fopen(hp.c_str(), cm.c_str());
  if (!f) return File();
  auto p = makeImpl(lp);
  p->f = f;
  return File(p);
}
bool FS::exists(const char* path) { return access(hostPath(path).c_str(), F_OK) == 0; }
bool FS::remove(const char* path) {
  std::string hp = hostPath(path);
  return !isDir(hp) && ::unlink(hp.c_str()) == 0;
}
bool FS::rename(const char* a, const char* b) { return ::rename(hostPath(a).c_str(), hostPath(b).c_str()) == 0; }
bool FS::mkdir(const char* path) {
  std::string hp = hostPath(path);
  return ::mkdir(hp.c_str(), 0755) == 0 || isDir(hp);
}
bool FS::rmdir(const char* path) { return ::rmdir(hostPath(path).c_str()) == 0; }

// ---- LittleFS ------------------------------------------------------------
static void removeTree(const std::string& hp) {
  if (DIR* d = opendir(hp.c_str())) {
    while (dirent* e = readdir(d)) {
      std::string n = e->d_name;
      if (n == "." || n == "..") continue;
      std::string c = hp + "/" + n;
      if (isDir(c)) { removeTree(c); ::rmdir(c.c_str()); }
      else ::unlink(c.c_str());
    }
    closedir(d);
  }
}

static size_t treeBytes(const std::string& hp) {
  size_t total = 0;
  if (DIR* d = opendir(hp.c_str())) {
    while (dirent* e = readdir(d)) {
      std::string n = e->d_name;
      if (n == "." || n == "..") continue;
      std::string c = hp + "/" + n;
      struct stat st;
      if (stat(c.c_str(), &st) != 0) continue;
      // LittleFS allocates 4 KB blocks.
      total += S_ISDIR(st.st_mode) ? 4096 + treeBytes(c) : ((size_t)st.st_size + 4095) / 4096 * 4096;
    }
    closedir(d);
  }
  return total;
}

bool LittleFSFS::begin(bool, const char*, uint8_t, const char*) {
  ::mkdir(sim::fsRoot().c_str(), 0755);
  return isDir(sim::fsRoot());
}
bool LittleFSFS::format() { removeTree(sim::fsRoot()); return true; }
size_t LittleFSFS::totalBytes() { return 0x450000; }  // spiffs partition in partitions.csv
size_t LittleFSFS::usedBytes() { return treeBytes(sim::fsRoot()); }

}  // namespace fs
