#ifndef PALA_WEB_UPLOAD_H
#define PALA_WEB_UPLOAD_H

// Mounts POST /upload (multipart book upload).
void registerUploadRoutes();

// Close any open tmp file and clear per-session upload state.
void resetBookUpload();

#endif  // PALA_WEB_UPLOAD_H
