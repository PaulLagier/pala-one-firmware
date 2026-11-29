#ifndef PALA_PURE_WIFI_STATUS_UTIL_H
#define PALA_PURE_WIFI_STATUS_UTIL_H

#include <stdint.h>

// Coarse stage of a non-blocking Wi-Fi station connection attempt.
enum class WifiStaStage : uint8_t { Idle, Scanning, Associating, Connected, Failed };

// Human-mappable reason an association attempt failed.
enum class WifiFailReason : uint8_t { None, NotFound, AuthFailed, ConnectionLost, TimedOut };

// Convert an RSSI measurement in dBm into a 0..4 signal bar count, or -1 when unknown.
inline int wifiRssiToBars(int32_t rssi, bool known) {
  if (!known)
    return -1;
  if (rssi >= -55)
    return 4;
  if (rssi >= -67)
    return 3;
  if (rssi >= -78)
    return 2;
  if (rssi >= -88)
    return 1;
  return 0;
}

// Discrete progress percentage (0..100) for the Wi-Fi connection progress bar.
inline int wifiConnectProgressPct(WifiStaStage stage, int profileCount, int candIdx, int candCount,
                                  bool startingHotspot) {
  if (startingHotspot)
    return 90;
  switch (stage) {
  case WifiStaStage::Scanning:
    return 20;
  case WifiStaStage::Associating: {
    if (candCount <= 1)
      return (profileCount > 1) ? 65 : 55;
    int clampedIdx = candIdx;
    if (clampedIdx < 0)
      clampedIdx = 0;
    else if (clampedIdx >= candCount)
      clampedIdx = candCount - 1;
    return 45 + (clampedIdx * 35) / candCount;
  }
  case WifiStaStage::Connected:
  case WifiStaStage::Failed:
    return 100;
  case WifiStaStage::Idle:
    return 0;
  }
  return 0;
}

#endif // PALA_PURE_WIFI_STATUS_UTIL_H
