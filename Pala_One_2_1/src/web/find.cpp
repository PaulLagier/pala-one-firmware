#include "src/web/find.h"

#include <WiFi.h>

#include "src/config.h"
#include "src/hal/packed_file_stream.h"
#include "src/state.h"
#include "src/storage/library.h"
#include "src/web/activity.h"

namespace {

int requireBookId(const char *arg = "id") {
  if (!server.hasArg(arg)) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_ID);
    return -1;
  }
  int id = server.arg(arg).toInt();
  if (id < 0 || id >= g_library.bookCount) {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_BAD_ID);
    return -1;
  }
  return id;
}

} // namespace

// ============================================================================
//  GET /readbook-text?path=<p>|id=N — stream decoded UTF-8 book bytes.
//
//  Decode incrementally; never load a complete book into device RAM.
// ============================================================================
static void handleReadbookText() {
  markWebActivity();
  int id = -1;
  if (server.hasArg("path")) {
    id = bookIndexForPath(server.arg("path"));
    if (id < 0 || id >= g_library.bookCount) {
      server.send(404, "text/plain; charset=utf-8", D_WEB_ERR_NOT_FOUND);
      return;
    }
  } else {
    id = requireBookId();
    if (id < 0)
      return;
  }

  String path = String(g_library.books[id].path);
  File f = FS.open(path, "r");
  if (!f) {
    server.send(404, "text/plain; charset=utf-8", D_WEB_ERR_OPEN_FAILED);
    return;
  }

  BookReadStream stream(f);
  if (!stream.valid()) {
    f.close();
    server.send(500, "text/plain", D_WEB_ERR_OPEN_FAILED);
    return;
  }
  size_t total = stream.size();
  server.setContentLength(total);
  server.send(200, "text/plain; charset=utf-8", "");
  WiFiClient client = server.client();

  uint8_t buf[2048];
  while (stream.available() && client.connected()) {
    size_t got = 0;
    while (got < sizeof(buf)) {
      const int byte = stream.read();
      if (byte < 0)
        break;
      buf[got++] = uint8_t(byte);
    }
    if (!got || client.write(buf, got) != got)
      break;
  }
  f.close();
}

void registerFindRoutes() {
  server.on("/readbook-text", HTTP_GET, handleReadbookText);
}
