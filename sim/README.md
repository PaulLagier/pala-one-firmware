# Device simulator

Runs the real firmware (`Pala_One_2_1.ino` and everything in `src/`) on your
laptop, in a window or headless from a script. No firmware file is changed
or forked. Only what sits below the firmware is faked: the Arduino core,
ESP-IDF, the e-ink driver, LittleFS, Preferences and Wi-Fi. See
[GOAL.md](GOAL.md) for the scope.

## Quick start

```bash
sim/run.sh
```

This builds what changed and opens the window. A fresh device comes with
the books in `sim/books/` (Pride and Prejudice). Closing the window puts
the device to sleep, and the next `sim/run.sh` wakes it where you left
off. `sim/run.sh --reset` starts from a factory-fresh device. Any
`pala_sim` option can follow, e.g. `sim/run.sh --script sim/scripts/tour.sim`.

## Build

Needs CMake 3.16+, a C++17 compiler, zlib and, for the window, SDL2
(`brew install sdl2`, `apt install libsdl2-dev`). Adafruit GFX and
U8g2_for_Adafruit_GFX are downloaded at the versions pinned in
`platformio.ini`.

`run.sh` does this for you (configure options go in
`PALA_SIM_CMAKE_ARGS`). By hand:

```bash
cmake -S sim -B sim/build
cmake --build sim/build -j
```

Useful configure options:

| Option | Default | |
|---|---|---|
| `-DPALA_LANG=LANG_ES_LA` | `LANG_EN` | UI language |
| `-DFW_ROOT=/path/to/Pala_One_2_1` | this repo | simulate another checkout |
| `-DPALA_SIM_SDL=OFF` | `ON` | headless runner only |
| `-DADAFRUIT_GFX_DIR=… -DU8G2_GFX_DIR=…` | download | use local copies (for example from `.pio/libdeps/`) |

## Run

```bash
sim/run.sh                     # or sim/build/pala_sim
```

The window shows the panel the way up you hold the device.

| Input | Does |
|---|---|
| Space, Enter, ↓ or left mouse | the button. Hold it to hold the button. |
| B | power cycle (battery out and in) |
| S | save a screenshot PNG to the current directory |
| R | rotate the view 180° |
| Q, Esc | close (the device goes to sleep, see below) |
| drop a file on the window | copy it into `/books/`. Press B so the library rescans. |

Timing is real: gestures use the firmware's own click classifier with
your configured timings, and the 120 s idle timeout really does put the
device to sleep. A full refresh flashes briefly (`--no-flash` turns that
off).

### Storage

`sim/data/` (or `--data DIR`) is the device's storage:

- `fs/` is LittleFS: books, page caches, screensavers, apps.
- `nvs/` holds Preferences, one file per namespace.
- `deep-sleep.bin` is a sleeping device: RTC memory, clock and panel.

Storage is kept across runs. A new data dir gets the books from
`sim/books/` (`--no-seed` skips that). `--reset` deletes `fs/`, `nvs/`
and `deep-sleep.bin`, like a factory-fresh device.

Closing the window (or Q, Esc, Ctrl-C) doesn't just kill the firmware.
The window hides and device time runs fast until the firmware's idle
timeout sends it to deep sleep, as if you put the device down. That
takes a moment and saves `deep-sleep.bin`, so the next start shows the
screensaver and a press wakes it into the same book and page, with
`RTC_DATA_ATTR` memory intact and the clock moved on by the real time in
between. If the firmware doesn't sleep within 5 s, the sim quits
without saving and the next start is a cold boot.

### Web pages (upload, settings, files)

The firmware's own web UI (`src/web`) is served on
`http://localhost:8080`, but only while the device has it on, as on the
real thing: open **Upload** from the library menu (six Shorts, then a
Double, on a fresh device). The panel then shows the address. Upload a
book, change settings, manage files, then leave the Upload screen.
`--http-port N` picks another port; `--http-public` serves it on your
network too, e.g. to try it from a phone.

The server is the firmware's code over a small fake of Arduino's
`WebServer`: one request per `handleClient()`, multipart uploads handed
to the upload handler in 1436-byte chunks in the same order as on the
ESP32. Speed, memory and dropped Wi-Fi are not modelled.

### Headless scripts

```bash
sim/build/pala_sim --script sim/scripts/tour.sim --frames /tmp/frames
```

This runs on a virtual clock, so a 2-minute idle timeout takes
milliseconds. `--frames DIR` saves every panel update as a PNG;
`shot FILE` in the script saves the panel at that moment.

```text
short | double | triple | quad | long | verylong | clickhold
                 a gesture, then 900 ms for the classifier to settle
down | up        raw button edges
hold 1200        press for 1200 ms
wait 500 | wait 2s
shot out.png
boot             power cycle
realtime 30s     run on the wall clock for 30 s, e.g. for curl
```

Headless runs start from power-on and discard a saved sleeping device;
`--resume` starts from it instead. `sim/scripts/web-smoke.sh` shows the
`realtime` + curl pattern (CI runs it).

Useful for bug reports ("run this script, look at frame 12"), for
checking a rendering change on a real book, and for agents working on
the UI without a device.

## How it works

- `shim/` holds fake system headers (`Arduino.h`, `Preferences.h`,
  `LittleFS.h`, `WiFi.h`, `WebServer.h`, `esp_sleep.h`,
  `heltec-eink-modules.h`, …). They are first on the include path, so the
  firmware's `#include <Arduino.h>` finds them.
- `core/` implements them. `hal_stubs.cpp` replaces the four `hal/` files
  that need a radio or executable heap (Wi-Fi, OTA, Improv provisioning,
  the app loader).
- The firmware, the fake core and the display libraries build into a
  loadable module, `pala_fw.so`. On deep sleep, restart or power cycle, the
  runner unloads it and loads a fresh copy, so every global resets as on a
  real boot. The `RTC_DATA_ATTR` section is copied across deep sleeps, like
  the ESP32's RTC memory.
- `platform/` is the device: clock, button GPIO and interrupt, panel,
  light and deep sleep, plus the SDL and script front ends. Button edges
  reach `btnISR()` with the timestamp of the actual press, so the
  classifier sees true durations even if the firmware was busy rendering.
- Everything runs on one thread. The firmware gives control back when it
  calls `delay()`, `millis()` or sleeps, just as the device's CPU would
  service an interrupt.

## What it does not tell you

Flash the device before merging anything where these matter:

- e-ink behaviour: ghosting, partial-refresh artefacts, real refresh
  duration (`--refresh-ms 1500,300` gives a rough feel), contrast.
- RAM and stack limits, heap fragmentation, flash and LittleFS speed.
  The laptop has far more of all of them.
- ISR races, the real ext0 wake path, battery readings (fixed at
  `--battery-mv`, about 70 %).
- Wi-Fi association and range, OTA and Improv provisioning. The web UI
  works (see above), but not its speed or memory use on the device.
- Apps (`/apps/*.bin`): these are ESP32-S3 machine code and cannot run
  here.

## When the build breaks

If the firmware starts using an Arduino or ESP-IDF API the simulator
doesn't know yet, the `Simulator` CI job fails with a missing declaration
or symbol. Add it to `sim/shim/` (and `sim/core/` if it needs behaviour).
Don't `#ifdef` the firmware.
