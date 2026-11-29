cmake_minimum_required(VERSION 3.16)
project(pala_sim C CXX)

# Pala One device simulator. See GOAL.md / README.md.
#
#   pala_fw   the firmware (.ino + src/) plus the fake Arduino core, built
#             as a loadable module. The runner reloads it on every simulated
#             boot so globals start fresh, like after a deep sleep.
#   pala_sim  the simulated device (clock, button, panel) and the front ends
#             (SDL window, headless script runner).

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

set(REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(FW_ROOT ${REPO_ROOT}/Pala_One_2_1 CACHE PATH "Firmware sketch folder to simulate")
set(SKETCH ${FW_ROOT})
set(PALA_LANG LANG_EN CACHE STRING "LANG_EN or LANG_DE")
option(PALA_SIM_SDL "Build the SDL window front end" ON)

# ---------------------------------------------------------------------------
#  Third-party display libraries, same versions as platformio.ini.
# ---------------------------------------------------------------------------
include(FetchContent)
set(ADAFRUIT_GFX_DIR "" CACHE PATH "Adafruit GFX Library checkout (optional)")
set(U8G2_GFX_DIR "" CACHE PATH "U8g2_for_Adafruit_GFX checkout (optional)")
# SOURCE_SUBDIR points at nothing so the libraries' own (ESP-IDF component)
# CMakeLists are not added; we only want their sources.
if(NOT ADAFRUIT_GFX_DIR)
  FetchContent_Declare(adafruit_gfx
    GIT_REPOSITORY https://github.com/adafruit/Adafruit-GFX-Library.git
    GIT_TAG 1.12.6 GIT_SHALLOW TRUE SOURCE_SUBDIR none)
  FetchContent_MakeAvailable(adafruit_gfx)
  set(ADAFRUIT_GFX_DIR ${adafruit_gfx_SOURCE_DIR})
endif()
if(NOT U8G2_GFX_DIR)
  FetchContent_Declare(u8g2_gfx
    GIT_REPOSITORY https://github.com/olikraus/U8g2_for_Adafruit_GFX.git
    GIT_TAG 1.8.0 GIT_SHALLOW TRUE SOURCE_SUBDIR none)
  FetchContent_MakeAvailable(u8g2_gfx)
  set(U8G2_GFX_DIR ${u8g2_gfx_SOURCE_DIR})
endif()

# ArduinoJson for the web API: the copy PlatformIO already fetched, else the
# same release the host tests pin.
set(_arduinojson_pio ${REPO_ROOT}/.pio/libdeps/wireless-paper-v1_2-en/ArduinoJson/src)
if(EXISTS ${_arduinojson_pio}/ArduinoJson.h)
  set(_arduinojson_default ${_arduinojson_pio})
endif()
set(ARDUINOJSON_DIR "${_arduinojson_default}" CACHE PATH "ArduinoJson src/ folder (optional)")
if(NOT ARDUINOJSON_DIR)
  if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
  endif()
  FetchContent_Declare(arduinojson
    URL https://github.com/bblanchon/ArduinoJson/archive/refs/tags/v7.2.1.tar.gz
    URL_HASH SHA256=2780504927533d64cf4256c57de51412b835b327ef4018c38d862b0664d36d4f
    SOURCE_SUBDIR none)
  FetchContent_MakeAvailable(arduinojson)
  set(ARDUINOJSON_DIR ${arduinojson_SOURCE_DIR}/src)
endif()

# ---------------------------------------------------------------------------
#  Firmware module
# ---------------------------------------------------------------------------
file(GLOB_RECURSE FW_SRC CONFIGURE_DEPENDS ${SKETCH}/src/*.cpp)
# Radio and OTA are replaced by core/hal_stubs.cpp.
list(FILTER FW_SRC EXCLUDE REGEX "/src/hal/(wifi|ota|wifi_provisioning)\\.cpp$")
list(FILTER FW_SRC EXCLUDE REGEX "/src/third_party/improv/")

set(INO_CPP ${CMAKE_CURRENT_BINARY_DIR}/Pala_One_2_1.ino.cpp)
configure_file(${SKETCH}/Pala_One_2_1.ino ${INO_CPP} COPYONLY)

add_library(pala_fw MODULE
  ${INO_CPP}
  ${FW_SRC}
  core/arduino_core.cpp
  core/fs.cpp
  core/preferences.cpp
  core/hal_stubs.cpp
  core/webserver.cpp
  ${ADAFRUIT_GFX_DIR}/Adafruit_GFX.cpp
  ${U8G2_GFX_DIR}/src/U8g2_for_Adafruit_GFX.cpp
  ${U8G2_GFX_DIR}/src/u8g2_fonts.c
)
# Fake system headers first, so <Arduino.h> etc. resolve to sim/shim.
target_include_directories(pala_fw PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/shim
  ${CMAKE_CURRENT_SOURCE_DIR}/platform
  ${SKETCH}
  ${ADAFRUIT_GFX_DIR}
  ${U8G2_GFX_DIR}/src
  ${ARDUINOJSON_DIR}
)
# What scripts/build_info.py injects on the device build (at configure time
# here; re-run cmake to refresh).
execute_process(COMMAND git rev-parse --short HEAD WORKING_DIRECTORY ${FW_ROOT}
  OUTPUT_VARIABLE PALA_GIT_SHA OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT PALA_GIT_SHA)
  set(PALA_GIT_SHA sim)
endif()
target_compile_definitions(pala_fw PRIVATE
  ARDUINO=10800 ESP32 ARDUINO_ARCH_ESP32 PALA_SIM
  WIRELESS_PAPER DISPLAY_V1_2 ${PALA_LANG})
set_source_files_properties(${SKETCH}/src/build_info.cpp PROPERTIES COMPILE_DEFINITIONS
  "FW_VERSION=\"sim-${PALA_GIT_SHA}\";BUILD_GIT_HASH=\"${PALA_GIT_SHA}\"")
find_package(ZLIB REQUIRED)
target_link_libraries(pala_fw PRIVATE ZLIB::ZLIB)   # shim/miniz.h
target_compile_options(pala_fw PRIVATE -w)   # firmware warnings belong to the device build
# g++ marks C++ inline statics STB_GNU_UNIQUE, which makes glibc refuse to
# unload the module, so globals would survive a simulated reboot.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(pala_fw PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-fno-gnu-unique>)
endif()
# Platform symbols (sim::*) come from the executable that loads the module.
if(APPLE)
  target_link_options(pala_fw PRIVATE -undefined dynamic_lookup)
endif()
set_target_properties(pala_fw PROPERTIES PREFIX "" SUFFIX ".so")

# ---------------------------------------------------------------------------
#  Runner
# ---------------------------------------------------------------------------
add_executable(pala_sim
  platform/device.cpp
  platform/png.cpp
  platform/script_frontend.cpp
  main.cpp
)
target_include_directories(pala_sim PRIVATE platform)
set_target_properties(pala_sim PROPERTIES ENABLE_EXPORTS ON)
target_compile_definitions(pala_sim PRIVATE
  PALA_FW_MODULE="$<TARGET_FILE:pala_fw>"
  PALA_SIM_DEFAULT_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data"
  PALA_SIM_SEED_BOOKS="${CMAKE_CURRENT_SOURCE_DIR}/books")
target_link_libraries(pala_sim PRIVATE ${CMAKE_DL_LIBS})
add_dependencies(pala_sim pala_fw)

if(PALA_SIM_SDL)
  find_package(SDL2 CONFIG QUIET)
  if(SDL2_FOUND)
    target_sources(pala_sim PRIVATE platform/sdl_frontend.cpp)
    target_compile_definitions(pala_sim PRIVATE PALA_SIM_HAVE_SDL=1)
    if(TARGET SDL2::SDL2)
      target_link_libraries(pala_sim PRIVATE SDL2::SDL2)
    else()
      target_link_libraries(pala_sim PRIVATE ${SDL2_LIBRARIES})
      target_include_directories(pala_sim PRIVATE ${SDL2_INCLUDE_DIRS})
    endif()
  else()
    message(WARNING "SDL2 not found: building the headless runner only")
  endif()
endif()
