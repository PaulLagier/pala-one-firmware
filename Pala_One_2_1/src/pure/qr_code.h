#ifndef PALA_PURE_QR_CODE_H
#define PALA_PURE_QR_CODE_H

#include <stddef.h>
#include <stdint.h>

// ============================================================================
//  Pure C++ ISO/IEC 18004 QR Code encoder (Byte mode, ECC Level L, V1..V6).
//
//  Zero heap allocation, host-testable without <Arduino.h>. Supports binary
//  and UTF-8 payloads up to 134 bytes (41x41 Version 6-L matrix).
// ============================================================================
struct QrMatrix {
  static constexpr int kMaxSize = 41;

  int size = 0;
  bool valid = false;
  uint8_t modules[kMaxSize * kMaxSize] = {0};

  bool get(int x, int y) const {
    if (x < 0 || y < 0 || x >= size || y >= size) {
      return false;
    }
    return modules[y * size + x] != 0;
  }
};

// Encode `len` bytes into the smallest Version 1..6 Level-L QR symbol.
// Returns `valid = false` if `data` is null (with len > 0) or `len > 134`.
QrMatrix encodeQrByte(const uint8_t *data, size_t len);

// Convenience overload for NUL-terminated C strings.
QrMatrix encodeQrText(const char *text);

// Format a standard WPA/open Wi-Fi QR payload:
//   WPA:  WIFI:T:WPA;S:<escaped ssid>;P:<escaped pass>;;
//   Open: WIFI:T:nopass;S:<escaped ssid>;;
// Escapes `\`, `;`, `,`, `:` with a preceding backslash.
// Returns chars written (excluding NUL), or 0 if arguments are invalid or
// the output buffer is too small.
size_t formatWifiQrPayload(const char *ssid, const char *pass, char *out, size_t outCap);

#endif // PALA_PURE_QR_CODE_H
