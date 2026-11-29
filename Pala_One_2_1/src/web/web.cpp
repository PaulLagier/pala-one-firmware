#include "src/web/web.h"

#include "src/web/api.h"
#include "src/web/bookmarks.h"
#include "src/web/files.h"
#include "src/web/find.h"
#include "src/web/screensavers.h"
#include "src/web/upload.h"
#include "src/web/web_assets.h"

// ============================================================================
//  Web routes — split per topic across the files in this directory. This
//  function is the single entry point called from setup() to mount them all.
//  Each `register*Routes` is an `HTTP_GET`/`HTTP_POST` registration on the
//  shared global `server`.
// ============================================================================
void registerWebRoutes() {
  WebAssets::registerRoutes(); // /assets/*
  registerApiRoutes();         // / (single-page app), /api/*
  registerFilesRoutes();       // /download-book
  registerBookmarksRoutes();   // /exportbm
  registerFindRoutes();        // /readbook-text
  registerScreensaverRoutes(); // /screensavers/{thumb,download}, /api/screensavers*
  registerUploadRoutes();      // /upload
}
