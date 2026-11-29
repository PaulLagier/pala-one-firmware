#ifndef PALA_WEB_API_SETTINGS_H
#define PALA_WEB_API_SETTINGS_H

#include <ArduinoJson.h>

#include "src/pure/arduino_compat.h"

void fillSettingsObject(JsonObject out, bool includeWifi = true);
bool validateSettingsObject(JsonObjectConst body, String &errOut, const char *&codeOut);
void applySettingsObject(JsonObjectConst body, bool includeWifi, bool &redrawOut,
                         bool &layoutChangedOut);
void finalizeSettingsDisplayUpdate(bool redraw, bool layoutChanged, uint32_t savedByte,
                                   bool readerActive);

#endif // PALA_WEB_API_SETTINGS_H
