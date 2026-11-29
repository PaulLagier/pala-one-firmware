#pragma once

// Firmware identity strings. Defined in build_info.cpp, the only translation
// unit that sees the per-commit FW_VERSION / BUILD_GIT_HASH macros, so a new
// commit recompiles one file instead of the whole firmware and framework.
namespace BuildInfo {
extern const char* const kFirmwareVersion;
extern const char* const kGitHash;
// Default library-screen header; includes the git hash when DEBUG_BUILD is on.
extern const char* const kHeaderTitle;
}
