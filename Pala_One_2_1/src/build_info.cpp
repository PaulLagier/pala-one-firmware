#include "src/build_info.h"

// scripts/build_info.py defines FW_VERSION and BUILD_GIT_HASH for this file
// only. Host-test and Arduino IDE builds skip that script, hence the fallbacks.
// Releases go through the PIO + tagged-CI flow, where the real values exist.
#ifndef FW_VERSION
#define FW_VERSION "dev-lf"
#endif

#ifndef BUILD_GIT_HASH
#define BUILD_GIT_HASH "unknown"
#endif

// DEBUG_BUILD = 1 shows the git hash in the on-device library screen header
// (the front face of the device). About screen + web UI always show the
// hash regardless — those are debug surfaces. Defaults on for local + main-
// branch CI builds; the release workflow sets PALA_DEBUG_BUILD=0 for tags.
#ifndef DEBUG_BUILD
#define DEBUG_BUILD 1
#endif

namespace BuildInfo {
const char* const kFirmwareVersion = FW_VERSION;
const char* const kGitHash = BUILD_GIT_HASH;
#if DEBUG_BUILD
const char* const kHeaderTitle = "Pala One " BUILD_GIT_HASH;
#else
const char* const kHeaderTitle = "Pala One";
#endif
}
