// Preferences (NVS) persisted per namespace: one line per key,
// "<key>\t<type>\t<hex bytes>".
#include <Preferences.h>

#include <sys/stat.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

static std::string toHex(const std::string& b) {
  static const char* d = "0123456789abcdef";
  std::string s;
  for (unsigned char c : b) { s += d[c >> 4]; s += d[c & 15]; }
  return s;
}
static std::string fromHex(const std::string& s) {
  std::string b;
  for (size_t i = 0; i + 1 < s.size(); i += 2) b += (char)std::stoi(s.substr(i, 2), nullptr, 16);
  return b;
}

bool Preferences::begin(const char* name, bool readOnly, const char*) {
  // NVS namespace names are limited to 15 chars; the device would fail.
  if (!name || std::strlen(name) > 15) return false;
  ns_ = name;
  readOnly_ = readOnly;
  open_ = true;
  load();
  return true;
}
void Preferences::end() { open_ = false; kv_.clear(); }

void Preferences::load() {
  kv_.clear();
  std::ifstream in(sim::nvsRoot() + "/" + ns_ + ".nvs");
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream ls(line);
    std::string k, t, v;
    if (std::getline(ls, k, '\t') && std::getline(ls, t, '\t')) {
      std::getline(ls, v);
      kv_[k] = {t.empty() ? 'i' : t[0], fromHex(v)};
    }
  }
}
void Preferences::save() {
  ::mkdir(sim::nvsRoot().c_str(), 0755);
  std::ofstream out(sim::nvsRoot() + "/" + ns_ + ".nvs", std::ios::trunc);
  for (auto& kv : kv_) out << kv.first << '\t' << kv.second.first << '\t' << toHex(kv.second.second) << '\n';
}

bool Preferences::clear() {
  if (!open_ || readOnly_) return false;
  kv_.clear();
  save();
  return true;
}
bool Preferences::remove(const char* k) {
  if (!open_ || readOnly_ || !kv_.erase(k)) return false;
  save();
  return true;
}
bool Preferences::isKey(const char* k) { return open_ && kv_.count(k); }

size_t Preferences::putRaw(const char* k, char type, const std::string& bytes) {
  // NVS keys are limited to 15 chars; writes with longer keys fail on device.
  if (!open_ || readOnly_ || !k || std::strlen(k) > 15) return 0;
  kv_[k] = {type, bytes};
  save();
  return bytes.size() ? bytes.size() : 1;
}
const std::string* Preferences::getRaw(const char* k, char type) {
  if (!open_ || !k) return nullptr;
  auto it = kv_.find(k);
  if (it == kv_.end() || it->second.first != type) return nullptr;
  return &it->second.second;
}

size_t Preferences::putNum(const char* k, int64_t v) {
  return putRaw(k, 'i', std::string((const char*)&v, sizeof v)) ? sizeof v : 0;
}
int64_t Preferences::getNum(const char* k, int64_t d) {
  const std::string* r = getRaw(k, 'i');
  if (!r || r->size() != sizeof(int64_t)) return d;
  int64_t v;
  std::memcpy(&v, r->data(), sizeof v);
  return v;
}
size_t Preferences::putFloat(const char* k, float v) { return putRaw(k, 'f', std::string((const char*)&v, sizeof v)); }
float Preferences::getFloat(const char* k, float d) {
  const std::string* r = getRaw(k, 'f');
  if (!r || r->size() != sizeof(float)) return d;
  float v;
  std::memcpy(&v, r->data(), sizeof v);
  return v;
}
size_t Preferences::putString(const char* k, const char* v) { return putRaw(k, 's', v ? v : ""); }
String Preferences::getString(const char* k, const String& d) {
  const std::string* r = getRaw(k, 's');
  return r ? String(r->c_str()) : d;
}
size_t Preferences::getString(const char* k, char* buf, size_t max) {
  const std::string* r = getRaw(k, 's');
  if (!r || !buf || r->size() + 1 > max) return 0;
  std::memcpy(buf, r->c_str(), r->size() + 1);
  return r->size() + 1;
}
size_t Preferences::putBytes(const char* k, const void* v, size_t n) {
  return putRaw(k, 'b', std::string((const char*)v, n)) ? n : 0;
}
size_t Preferences::getBytesLength(const char* k) {
  const std::string* r = getRaw(k, 'b');
  return r ? r->size() : 0;
}
size_t Preferences::getBytes(const char* k, void* buf, size_t max) {
  const std::string* r = getRaw(k, 'b');
  if (!r || r->size() > max) return 0;
  std::memcpy(buf, r->data(), r->size());
  return r->size();
}
