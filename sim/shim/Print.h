// Arduino Print / Stream for the simulator.
#ifndef SIM_PRINT_H
#define SIM_PRINT_H

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "WString.h"

class Print;

// As in the Arduino core; ArduinoJson converts Printable values.
class Printable {
public:
  virtual ~Printable() = default;
  virtual size_t printTo(Print& p) const = 0;
};

class Print {
public:
  virtual ~Print() = default;
  virtual size_t write(uint8_t c) = 0;
  virtual size_t write(const uint8_t* buf, size_t n) {
    size_t k = 0;
    while (n--) k += write(*buf++);
    return k;
  }
  size_t write(const char* s) { return s ? write((const uint8_t*)s, std::strlen(s)) : 0; }
  size_t write(const char* s, size_t n) { return write((const uint8_t*)s, n); }
  virtual void flush() {}

  size_t print(const char* s) { return write(s); }
  size_t print(const __FlashStringHelper* s) { return write(reinterpret_cast<const char*>(s)); }
  size_t print(const String& s) { return write(s.c_str(), s.length()); }
  size_t print(char c) { return write((uint8_t)c); }
  size_t print(int v, int base = DEC) { return print(String(v, (unsigned char)base)); }
  size_t print(unsigned v, int base = DEC) { return print(String(v, (unsigned char)base)); }
  size_t print(long v, int base = DEC) { return print(String(v, (unsigned char)base)); }
  size_t print(unsigned long v, int base = DEC) { return print(String(v, (unsigned char)base)); }
  size_t print(long long v, int base = DEC) { return print(String(v, (unsigned char)base)); }
  size_t print(unsigned long long v, int base = DEC) { return print(String(v, (unsigned char)base)); }
  size_t print(double v, int prec = 2) { return print(String(v, (unsigned)prec)); }

  size_t println() { return write("\r\n"); }
  template <typename T> size_t println(const T& v) { size_t n = print(v); return n + println(); }
  template <typename T> size_t println(const T& v, int b) { size_t n = print(v, b); return n + println(); }

  size_t printf(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int n = std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return 0;
    return write((const uint8_t*)buf, (size_t)std::min(n, (int)sizeof buf - 1));
  }
};

class Stream : public Print {
public:
  virtual int available() = 0;
  virtual int read() = 0;
  virtual int peek() { return -1; }
  void setTimeout(unsigned long ms) { timeout_ = ms; }
  size_t readBytes(uint8_t* buf, size_t n) {
    size_t k = 0;
    while (k < n) { int c = read(); if (c < 0) break; buf[k++] = (uint8_t)c; }
    return k;
  }
  size_t readBytes(char* buf, size_t n) { return readBytes((uint8_t*)buf, n); }
  String readString() { String s; int c; while ((c = read()) >= 0) s += (char)c; return s; }
  String readStringUntil(char t) {
    String s; int c;
    while ((c = read()) >= 0 && c != t) s += (char)c;
    return s;
  }

protected:
  unsigned long timeout_ = 1000;
};

#endif
