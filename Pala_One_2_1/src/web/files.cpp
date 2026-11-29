#include "src/web/files.h"

#include <WiFi.h>

#include "src/config.h"
#include "src/state.h"
#include "src/hal/packed_file_stream.h"
#include "src/pure/paths.h"
#include "src/storage/library.h"
#include "src/web/activity.h"

// ============================================================================
//  /download-book  — GET: stream raw .txt/.md/.pbt bytes (?path=<p> or ?id=N)
// ============================================================================

static void handleDownloadBook() {
  markWebActivity();
  int id = -1;
  if (server.hasArg("path")) {
    id = bookIndexForPath(server.arg("path"));
    if (id < 0 || id >= g_library.bookCount) {
      server.send(404, "text/plain; charset=utf-8", D_WEB_ERR_NOT_FOUND);
      return;
    }
  } else if (server.hasArg("id")) {
    id = server.arg("id").toInt();
    if (id < 0 || id >= g_library.bookCount) {
      server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_BAD_ID);
      return;
    }
  } else {
    server.send(400, "text/plain; charset=utf-8", D_WEB_ERR_MISSING_ID);
    return;
  }

  String path = String(g_library.books[id].path);
  File f = FS.open(path, "r");
  if (!f) {
    server.send(404, "text/plain; charset=utf-8", D_WEB_ERR_NOT_FOUND);
    return;
  }

  String filename = lastPathComponent(path);
  const char* contentType = isPackedBook(f)            ? "application/octet-stream"
                            : filename.endsWith(".md") ? "text/markdown; charset=utf-8"
                                                       : "text/plain; charset=utf-8";
  server.setContentLength(f.size());
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Content-Disposition",
                    "attachment; filename=\"" + filename + "\"");
  server.send(200, contentType, "");

  WiFiClient client = server.client();
  uint8_t buf[2048];
  while (f.available() && client.connected()) {
    size_t n = f.read(buf, sizeof(buf));
    if (n > 0 && client.write(buf, n) != n) break;
  }
  f.close();
}

void registerFilesRoutes() {
  server.on("/download-book", HTTP_GET, handleDownloadBook);
}
