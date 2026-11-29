#pragma once
#include "../../improv_serial/stubs/Arduino.h"
#include "serial.h"
extern TestSerial Serial;
struct HWCDC {
  inline static bool plugged = true;
  static bool isPlugged() { return plugged; }
};
