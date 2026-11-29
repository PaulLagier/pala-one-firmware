cmake_minimum_required(VERSION 3.13)
project(pala_md_twin C CXX)

# Off-device twin of the reader's body-text renderer. Builds the firmware's
# own paginator / font / text sources against the shims in shim/.
#
#   FW_ROOT   firmware sketch folder (default: this repo's Pala_One_2_1).
#             Point it at an exported older tree to compare versions.
#   U8G2_DIR  U8g2_for_Adafruit_GFX/src (PlatformIO fetches it into .pio).
#   MD_TWIN_LEGACY  build against the v2 renderer (no md_stream).

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(FW_ROOT ${REPO_ROOT}/Pala_One_2_1 CACHE PATH "Firmware sketch folder")
set(_u8g2_default ${REPO_ROOT}/.pio/libdeps/wireless-paper-v1_2-en/U8g2_for_Adafruit_GFX/src)
if(NOT EXISTS ${_u8g2_default}/U8g2_for_Adafruit_GFX.cpp)
  set(_u8g2_default ${REPO_ROOT}/.pio/libdeps/wireless-paper-v1_2/U8g2_for_Adafruit_GFX/src)
endif()
set(U8G2_DIR ${_u8g2_default}
    CACHE PATH "U8g2_for_Adafruit_GFX/src")
option(MD_TWIN_LEGACY "Build against the v2 (pre-resolver) renderer" OFF)

if(NOT EXISTS ${U8G2_DIR}/U8g2_for_Adafruit_GFX.cpp)
  message(FATAL_ERROR "U8g2_for_Adafruit_GFX not found in ${U8G2_DIR}. "
                      "Run `pio pkg install -e wireless-paper-v1_2-en` or pass -DU8G2_DIR=...")
endif()

set(FW_SRC
  ${FW_ROOT}/src/pure/paginator.cpp
  ${FW_ROOT}/src/pure/text_util.cpp
  ${FW_ROOT}/src/pure/paths.cpp
  ${FW_ROOT}/src/pure/bookmark_label.cpp
  ${FW_ROOT}/src/ui/font.cpp
  ${FW_ROOT}/src/ui/text.cpp
  ${FW_ROOT}/src/ui/language_fonts.cpp
)
if(NOT MD_TWIN_LEGACY)
  list(APPEND FW_SRC ${FW_ROOT}/src/pure/md_style.cpp ${FW_ROOT}/src/pure/md_stream.cpp)
endif()

add_executable(md_twin
  main.cpp
  ${FW_SRC}
  ${U8G2_DIR}/U8g2_for_Adafruit_GFX.cpp
  ${U8G2_DIR}/u8g2_fonts.c
)
# Shims first so they win over the firmware's own state.h / display.h.
target_include_directories(md_twin PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/shim
  ${FW_ROOT}
  ${FW_ROOT}/src
  ${U8G2_DIR}
)
target_compile_definitions(md_twin PRIVATE LANG_EN=1
  MD_TWIN_FONT_RENDER=\"${FW_ROOT}/src/ui/font_render.h\")
if(MD_TWIN_LEGACY)
  target_compile_definitions(md_twin PRIVATE MD_TWIN_LEGACY=1)
endif()
