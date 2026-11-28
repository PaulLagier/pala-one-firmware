// Arduino `String` for the simulator, backed by std::string.
// Semantics follow arduino-esp32's WString (indexOf returns -1, substring
// clamps, toInt parses a leading integer, ...).
#ifndef SIM_WSTRING_H
#define SIM_WSTRING_H

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

class __FlashStringHelper;
#define F(s) (reinterpret_cast<const __FlashStringHelper*>(s))
#define FPSTR(s) (reinterpret_cast<const __FlashStringHelper*>(s))

#ifndef DEC
#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2
#endif

class String {
public:
  String() = default;
  String(const char* s) : s_(s ? s : "") {}
  String(const char* s, unsigned n) : s_(s ? std::string(s, n) : std::string()) {}
  String(const __FlashStringHelper* s) : s_(s ? reinterpret_cast<const char*>(s) : "") {}
  String(const std::string& s) : s_(s) {}
  String(const String&) = default;
  String(String&&) noexcept = default;
  String& operator=(const String&) = default;
  String& operator=(String&&) noexcept = default;
  String& operator=(const char* s) { s_ = s ? s : ""; return *this; }

  explicit String(char c) { s_.assign(1, c); }
  String(unsigned char v, unsigned char base = 10) { fromU(v, base); }
  String(int v, unsigned char base = 10) { fromS(v, base); }
  String(unsigned v, unsigned char base = 10) { fromU(v, base); }
  String(long v, unsigned char base = 10) { fromS(v, base); }
  String(unsigned long v, unsigned char base = 10) { fromU(v, base); }
  String(long long v, unsigned char base = 10) { fromS(v, base); }
  String(unsigned long long v, unsigned char base = 10) { fromU(v, base); }
  String(float v, unsigned int prec = 2) { fromF(v, prec); }
  String(double v, unsigned int prec = 2) { fromF(v, prec); }

  const char* c_str() const { return s_.c_str(); }
  unsigned length() const { return (unsigned)s_.size(); }
  bool isEmpty() const { return s_.empty(); }
  bool reserve(unsigned n) { s_.reserve(n); return true; }
  const std::string& str() const { return s_; }
  char* begin() { return &s_[0]; }
  char* end() { return &s_[0] + s_.size(); }
  const char* begin() const { return s_.data(); }
  const char* end() const { return s_.data() + s_.size(); }

  char operator[](unsigned i) const { return i < s_.size() ? s_[i] : 0; }
  char& operator[](unsigned i) { return s_[i]; }
  char charAt(unsigned i) const { return (*this)[i]; }
  void setCharAt(unsigned i, char c) { if (i < s_.size()) s_[i] = c; }

  // Concatenation. Anything String can be built from can be appended.
  bool concat(const String& o) { s_ += o.s_; return true; }
  bool concat(const char* o) { if (o) s_ += o; return true; }
  bool concat(const char* o, unsigned n) { if (o) s_.append(o, n); return true; }
  bool concat(char c) { s_ += c; return true; }
  template <typename T> bool concat(T v) { s_ += String(v).s_; return true; }
  String& operator+=(const String& o) { concat(o); return *this; }
  String& operator+=(const char* o) { concat(o); return *this; }
  String& operator+=(char c) { concat(c); return *this; }
  template <typename T> String& operator+=(T v) { concat(v); return *this; }

  friend String operator+(const String& a, const String& b) { String r(a); r += b; return r; }
  friend String operator+(const String& a, const char* b) { String r(a); r += b; return r; }
  friend String operator+(const char* a, const String& b) { String r(a); r += b; return r; }
  friend String operator+(const String& a, char b) { String r(a); r += b; return r; }
  friend String operator+(char a, const String& b) { String r(a); r += b; return r; }
  template <typename T, typename = typename std::enable_if<std::is_arithmetic<T>::value>::type>
  friend String operator+(const String& a, T b) { String r(a); r += String(b); return r; }
  template <typename T, typename = typename std::enable_if<std::is_arithmetic<T>::value>::type>
  friend String operator+(T a, const String& b) { String r(a); r += b; return r; }

  bool equals(const String& o) const { return s_ == o.s_; }
  bool equals(const char* o) const { return o && s_ == o; }
  bool equalsIgnoreCase(const String& o) const {
    if (s_.size() != o.s_.size()) return false;
    for (size_t i = 0; i < s_.size(); i++)
      if (std::tolower((unsigned char)s_[i]) != std::tolower((unsigned char)o.s_[i])) return false;
    return true;
  }
  int compareTo(const String& o) const { return s_.compare(o.s_); }
  bool operator==(const String& o) const { return s_ == o.s_; }
  bool operator==(const char* o) const { return equals(o); }
  bool operator!=(const String& o) const { return s_ != o.s_; }
  bool operator!=(const char* o) const { return !equals(o); }
  bool operator<(const String& o) const { return s_ < o.s_; }
  bool operator>(const String& o) const { return s_ > o.s_; }
  bool operator<=(const String& o) const { return s_ <= o.s_; }
  bool operator>=(const String& o) const { return s_ >= o.s_; }
  friend bool operator==(const char* a, const String& b) { return b.equals(a); }
  friend bool operator!=(const char* a, const String& b) { return !b.equals(a); }
  explicit operator bool() const { return true; }

  bool startsWith(const String& p) const { return s_.compare(0, p.s_.size(), p.s_) == 0 && s_.size() >= p.s_.size(); }
  bool startsWith(const String& p, unsigned off) const {
    return off <= s_.size() && s_.compare(off, p.s_.size(), p.s_) == 0 && s_.size() - off >= p.s_.size();
  }
  bool endsWith(const String& p) const {
    return s_.size() >= p.s_.size() && s_.compare(s_.size() - p.s_.size(), p.s_.size(), p.s_) == 0;
  }

  int indexOf(char c, unsigned from = 0) const { return pos(s_.find(c, from)); }
  int indexOf(const String& t, unsigned from = 0) const { return pos(s_.find(t.s_, from)); }
  int indexOf(const char* t, unsigned from = 0) const { return pos(s_.find(t ? t : "", from)); }
  int lastIndexOf(char c) const { return pos(s_.rfind(c)); }
  int lastIndexOf(char c, unsigned from) const { return pos(s_.rfind(c, from)); }
  int lastIndexOf(const String& t) const { return pos(s_.rfind(t.s_)); }
  int lastIndexOf(const String& t, unsigned from) const { return pos(s_.rfind(t.s_, from)); }

  String substring(unsigned from) const { return from >= s_.size() ? String() : String(s_.substr(from)); }
  String substring(unsigned from, unsigned to) const {
    if (from > to) std::swap(from, to);
    if (from >= s_.size()) return String();
    if (to > s_.size()) to = (unsigned)s_.size();
    return String(s_.substr(from, to - from));
  }

  void replace(char a, char b) { std::replace(s_.begin(), s_.end(), a, b); }
  void replace(const String& a, const String& b) {
    if (a.s_.empty()) return;
    size_t p = 0;
    while ((p = s_.find(a.s_, p)) != std::string::npos) {
      s_.replace(p, a.s_.size(), b.s_);
      p += b.s_.size();
    }
  }
  void remove(unsigned idx) { if (idx < s_.size()) s_.erase(idx); }
  void remove(unsigned idx, unsigned n) { if (idx < s_.size()) s_.erase(idx, n); }
  void toLowerCase() { for (auto& c : s_) c = (char)std::tolower((unsigned char)c); }
  void toUpperCase() { for (auto& c : s_) c = (char)std::toupper((unsigned char)c); }
  void trim() {
    size_t a = 0, b = s_.size();
    while (a < b && std::isspace((unsigned char)s_[a])) a++;
    while (b > a && std::isspace((unsigned char)s_[b - 1])) b--;
    s_ = s_.substr(a, b - a);
  }

  // `long` is 32-bit on the ESP32, so int keeps the device's overflow behaviour.
  int toInt() const { return (int)std::strtol(s_.c_str(), nullptr, 10); }
  float toFloat() const { return std::strtof(s_.c_str(), nullptr); }
  double toDouble() const { return std::strtod(s_.c_str(), nullptr); }

  void toCharArray(char* buf, unsigned n, unsigned from = 0) const { getBytes((unsigned char*)buf, n, from); }
  void getBytes(unsigned char* buf, unsigned n, unsigned from = 0) const {
    if (!n || !buf) return;
    if (from >= s_.size()) { buf[0] = 0; return; }
    unsigned k = std::min<unsigned>(n - 1, (unsigned)s_.size() - from);
    std::memcpy(buf, s_.data() + from, k);
    buf[k] = 0;
  }

private:
  static int pos(size_t p) { return p == std::string::npos ? -1 : (int)p; }
  void fromU(unsigned long long v, unsigned base) {
    if (base == 10) { s_ = std::to_string(v); return; }
    char b[72]; int i = 70; b[71] = 0;
    do { int d = (int)(v % base); b[i--] = (char)(d < 10 ? '0' + d : 'a' + d - 10); v /= base; } while (v && i >= 0);
    s_ = &b[i + 1];
  }
  void fromS(long long v, unsigned base) {
    if (base == 10) { s_ = std::to_string(v); return; }
    fromU((unsigned long long)v, base);
  }
  void fromF(double v, unsigned prec) { char b[64]; std::snprintf(b, sizeof b, "%.*f", (int)prec, v); s_ = b; }

  std::string s_;
};

#endif
