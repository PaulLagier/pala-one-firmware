#ifndef PALA_UI_WIFI_CONNECT_VIEW_H
#define PALA_UI_WIFI_CONNECT_VIEW_H

#include "src/hal/wifi.h"

// Draws a compact 4-bar Wi-Fi signal strength indicator (15x9 px) bottom-aligned to `baselineY`.
void drawWifiSignalBars(int x, int baselineY, int bars);

// Renders live Wi-Fi STA connection progress (scanning, candidate failover, or hotspot transition).
void drawWifiConnectingView(const char *header, const WifiStaStatus &status,
                            bool startingHotspot, const char *footerHint);

// Renders STA connection failure details with a Retry action and Back hint.
void drawWifiFailedView(const char *header, const WifiStaStatus &status);

#endif // PALA_UI_WIFI_CONNECT_VIEW_H
