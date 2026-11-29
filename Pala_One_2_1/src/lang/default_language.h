#pragma once
// Initial default for every translation unit. PlatformIO supplies LANG_*;
// Arduino IDE users choose the fallback here. Runtime selection is persistent.
#if (defined(LANG_EN) + defined(LANG_DE)) > 1
#error Select only one initial language
#endif
#if !defined(LANG_EN) && !defined(LANG_DE)
#define LANG_EN
// Replace the preceding line with LANG_DE to change the fallback.
#endif
