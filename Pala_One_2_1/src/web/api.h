#ifndef PALA_WEB_API_H
#define PALA_WEB_API_H

#include <ArduinoJson.h>

#include "src/pure/arduino_compat.h"
#include "src/web/activity.h"

// JSON API used by the single-page app. Every route answers with
// `application/json`; failures carry `{"ok":false,"error":"..."}` and an
// HTTP status. Mutations are POST with a JSON body (`server.arg("plain")`).
//
//   GET  /api/bootstrap  /api/status  /api/library  /api/bookmarks
//   GET  /api/settings   /api/backup
//   POST /api/folders  /api/folders/delete
//   POST /api/books/move  /api/books/delete  /api/books/format  /api/books/jump
//   POST /api/books/repack (multipart, see repack.h)
//   POST /api/bookmarks/delete  /api/settings  /api/restore  /api/reset
//
// The screensaver routes live in src/web/screensavers.cpp next to their
// upload stream handler.
void registerApiRoutes();
void registerSettingsApiRoutes();

void sendJson(int status, const JsonDocument &doc);
void sendJsonOk();
void sendJsonError(int status, const String &error, const char *code = nullptr);
// Parses the request body into `doc`. Sends a 400 and returns false when
// the body is missing or is not a JSON object.
bool readJsonBody(JsonDocument &doc);

#endif // PALA_WEB_API_H
