#ifndef PALA_WEB_FILES_H
#define PALA_WEB_FILES_H

// Mounts GET /download-book (?path=<p> or ?id=N) to serve raw .txt/.md/.pbt bytes.
void registerFilesRoutes();

#endif  // PALA_WEB_FILES_H
