#ifndef SIM_IPADDRESS_H
#define SIM_IPADDRESS_H
#include <cstdint>
#include "WString.h"
class IPAddress {
public:
  IPAddress(uint8_t a = 0, uint8_t b = 0, uint8_t c = 0, uint8_t d = 0) : o_{a, b, c, d} {}
  String toString() const {
    char s[16];
    std::snprintf(s, sizeof s, "%u.%u.%u.%u", o_[0], o_[1], o_[2], o_[3]);
    return String(s);
  }
  uint8_t operator[](int i) const { return o_[i]; }
private:
  uint8_t o_[4];
};
#endif
