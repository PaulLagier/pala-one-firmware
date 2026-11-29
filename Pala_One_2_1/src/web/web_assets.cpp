#include "src/web/web_assets.h"
#include "src/state.h"
#include "src/web/activity.h"

namespace WebAssets {
void serve(Id id, bool immutable) {
  markWebActivity();
  const auto &item = get(id);
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control",
                    immutable ? "public, max-age=31536000, immutable" : "public, max-age=3600");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.send_P(200, item.mime, reinterpret_cast<const char *>(item.gzip), item.gzipSize);
}
void registerRoutes() {
  for (size_t i = 0; i < static_cast<size_t>(Id::Count); ++i) {
    const auto id = static_cast<Id>(i);
    server.on(get(id).url, HTTP_GET, [id]() { serve(id); });
  }
}
} // namespace WebAssets
