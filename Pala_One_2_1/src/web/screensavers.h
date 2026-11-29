#ifndef PALA_WEB_SCREENSAVERS_H
#define PALA_WEB_SCREENSAVERS_H

// Mounts the in-firmware screensaver editor + slot manager:
//
//   GET  /screensavers              editor page + slot grid + mode picker
//   POST /screensavers/upload       multipart upload, query `slot=N` or `single=1`
//   GET  /screensavers/thumb        ?slot=N or ?single=1 — returns a BMP
//   GET  /screensavers/download     ?slot=N or ?single=1 — raw .bin download
//   POST /screensavers/delete       slot=N or single=1 (removes legacy /sleep.bin)
//   POST /screensavers/mode         mode=single|cycle|shuffle
//
// plus the JSON equivalents under /api/screensavers (list, upload,
// select, delete) for the single-page app.
//
// All upload routes register a stream handler + a final response handler;
// per-session state lives file-static inside the .cpp.
void registerScreensaverRoutes();

// Close any open tmp file and clear all per-session fields. Called by the
// upload screen at session start/stop so a stale field from a prior session
// can't leak through.
void resetScreensaverUpload();

#endif  // PALA_WEB_SCREENSAVERS_H
