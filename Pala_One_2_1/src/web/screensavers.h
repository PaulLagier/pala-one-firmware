#ifndef PALA_WEB_SCREENSAVERS_H
#define PALA_WEB_SCREENSAVERS_H

// Mounts screensaver asset + SPA API endpoints:
//   GET  /screensavers/thumb        (?slot=N or ?single=1 — 1-bit BMP)
//   GET  /screensavers/download     (?slot=N or ?single=1 — raw 3904B .bin)
//   GET  /api/screensavers
//   POST /api/screensavers/upload   (?slot=N or ?single=1)
//   POST /api/screensavers/select
//   POST /api/screensavers/delete
void registerScreensaverRoutes();

// Close any open tmp file and clear per-session upload state.
void resetScreensaverUpload();

#endif  // PALA_WEB_SCREENSAVERS_H
