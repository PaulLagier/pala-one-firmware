#pragma once
#include "src/lang/default_language.h"
// Firmware uses runtime catalogs. Host adapter tests can retain literal tables;
// dedicated runtime tests enable PALA_RUNTIME_LANG and exercise the same core.
#if defined(ARDUINO) || defined(PALA_RUNTIME_LANG)
#include "src/lang/locale_core.h"
#include "src/lang/join.h"
#else
#if !defined(LANG_EN) && !defined(LANG_DE)
  #pragma message ("No LANG_* selected; defaulting to LANG_EN. Pick LANG_EN or LANG_DE explicitly to silence this.")
  #define LANG_EN
#endif

#include "src/lang/en.h"

#endif
