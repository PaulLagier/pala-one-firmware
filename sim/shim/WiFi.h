// Wi-Fi is not simulated: the radio is always off. Screens that need it
// (upload, OTA) show their "no connection" paths.
#ifndef SIM_WIFI_H
#define SIM_WIFI_H
#include "Arduino.h"
#include "IPAddress.h"
#include "WiFiClient.h"

typedef enum { WIFI_OFF = 0, WIFI_STA, WIFI_AP, WIFI_AP_STA } wifi_mode_t;
typedef enum {
  WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL, WL_SCAN_COMPLETED, WL_CONNECTED,
  WL_CONNECT_FAILED, WL_CONNECTION_LOST, WL_DISCONNECTED,
} wl_status_t;

class WiFiClass {
public:
  bool mode(wifi_mode_t) { return true; }
  wifi_mode_t getMode() { return WIFI_OFF; }
  wl_status_t begin(const char*, const char* = nullptr) { return WL_CONNECT_FAILED; }
  wl_status_t status() { return WL_DISCONNECTED; }
  bool disconnect(bool = false, bool = false) { return true; }
  bool softAP(const char*, const char* = nullptr, int = 1, int = 0, int = 4) { return true; }
  bool softAPdisconnect(bool = false) { return true; }
  IPAddress softAPIP() { return IPAddress(192, 168, 4, 1); }
  IPAddress localIP() { return IPAddress(); }
  String SSID() { return String(); }
  int8_t RSSI() { return 0; }
  bool setHostname(const char*) { return true; }
  void setSleep(bool) {}
  void persistent(bool) {}
  void setAutoReconnect(bool) {}
};
extern WiFiClass WiFi;
#endif
