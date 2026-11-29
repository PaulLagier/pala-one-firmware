#ifndef PALA_WEB_ACTIVITY_H
#define PALA_WEB_ACTIVITY_H

// Notify the active HTTP host (UploadScreen) of incoming web traffic so its
// inactivity timeout resets while the user is actively interacting.
void markWebActivity();

#endif // PALA_WEB_ACTIVITY_H
