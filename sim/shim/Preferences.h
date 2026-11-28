// Arduino-esp32 Preferences (NVS) persisted as one file per namespace under
// sim::nvsRoot(). Values are written through on every put, like NVS.
#ifndef SIM_PREFERENCES_H
#define SIM_PREFERENCES_H

#include <map>
#include <string>
#include <vector>
#include "Arduino.h"

class Preferences {
public:
  bool begin(const char* name, bool readOnly = false, const char* partition = nullptr);
  void end();
  bool clear();
  bool remove(const char* key);
  bool isKey(const char* key);

  size_t putChar(const char* k, int8_t v) { return putNum(k, v); }
  size_t putUChar(const char* k, uint8_t v) { return putNum(k, v); }
  size_t putShort(const char* k, int16_t v) { return putNum(k, v); }
  size_t putUShort(const char* k, uint16_t v) { return putNum(k, v); }
  size_t putInt(const char* k, int32_t v) { return putNum(k, v); }
  size_t putUInt(const char* k, uint32_t v) { return putNum(k, v); }
  size_t putLong(const char* k, int32_t v) { return putNum(k, v); }
  size_t putULong(const char* k, uint32_t v) { return putNum(k, v); }
  size_t putLong64(const char* k, int64_t v) { return putNum(k, v); }
  size_t putULong64(const char* k, uint64_t v) { return putNum(k, (int64_t)v); }
  size_t putBool(const char* k, bool v) { return putNum(k, v ? 1 : 0); }
  size_t putFloat(const char* k, float v);
  size_t putString(const char* k, const char* v);
  size_t putString(const char* k, const String& v) { return putString(k, v.c_str()); }
  size_t putBytes(const char* k, const void* v, size_t n);

  int8_t getChar(const char* k, int8_t d = 0) { return (int8_t)getNum(k, d); }
  uint8_t getUChar(const char* k, uint8_t d = 0) { return (uint8_t)getNum(k, d); }
  int16_t getShort(const char* k, int16_t d = 0) { return (int16_t)getNum(k, d); }
  uint16_t getUShort(const char* k, uint16_t d = 0) { return (uint16_t)getNum(k, d); }
  int32_t getInt(const char* k, int32_t d = 0) { return (int32_t)getNum(k, d); }
  uint32_t getUInt(const char* k, uint32_t d = 0) { return (uint32_t)getNum(k, d); }
  int32_t getLong(const char* k, int32_t d = 0) { return (int32_t)getNum(k, d); }
  uint32_t getULong(const char* k, uint32_t d = 0) { return (uint32_t)getNum(k, d); }
  int64_t getLong64(const char* k, int64_t d = 0) { return getNum(k, d); }
  uint64_t getULong64(const char* k, uint64_t d = 0) { return (uint64_t)getNum(k, (int64_t)d); }
  bool getBool(const char* k, bool d = false) { return getNum(k, d ? 1 : 0) != 0; }
  float getFloat(const char* k, float d = NAN);
  String getString(const char* k, const String& d = String());
  size_t getString(const char* k, char* buf, size_t max);
  size_t getBytesLength(const char* k);
  size_t getBytes(const char* k, void* buf, size_t max);
  size_t freeEntries() { return 500; }

private:
  size_t putNum(const char* k, int64_t v);
  int64_t getNum(const char* k, int64_t d);
  size_t putRaw(const char* k, char type, const std::string& bytes);
  const std::string* getRaw(const char* k, char type);
  void load();
  void save();

  std::string ns_;
  bool open_ = false;
  bool readOnly_ = false;
  // key -> (type tag, raw bytes)
  std::map<std::string, std::pair<char, std::string>> kv_;
};

#endif
