# Device simulator: goal

## Goal

Run the whole Pala One UI on a laptop, so layout, navigation and reader
changes can be tried in seconds without flashing.

"Whole UI" means the real `setup()` / `loop()` from `Pala_One_2_1.ino`
and the real `src/ui`, `src/storage` and `src/pure` code, not a
reimplementation of them. The simulator only replaces what sits below the
firmware: the Arduino core, the ESP-IDF, the e-ink driver, LittleFS,
Preferences and Wi-Fi.

## Success criteria

1. **No firmware forks.** The simulator compiles the firmware sources as they
   are. Fakes live in `sim/` and are found through the include path. Any
   firmware change must be small, justified and harmless on the device.
2. **Pixel-identical rendering.** Same 250×122 1-bit framebuffer, same u8g2
   fonts, same Adafruit_GFX primitives, same 180° rotation and flip setting.
3. **Real input path.** Clicks become GPIO edges fed to the real click
   classifier in `src/hal/input.cpp`, so Short, Double, Long, VeryLong and
   ClickHold behave as on the device, with the user's configured timings.
4. **Real persistence.** LittleFS is a folder on disk (`sim/fs/` by default);
   books are dropped in `books/`. Preferences survive restarts through a
   JSON file. Deep sleep ends the loop and "wakes" on the next click, like
   the device.
5. **Two front ends:**
   - an interactive SDL window with a scaled panel. Space or a mouse click
     is the button; holding it holds the button.
   - a headless scripted mode: `press short`, `hold 1200`, `wait 500`,
     `shot out.png`. Good for bug reports, CI golden images and agents.
6. **E-ink awareness, cheaply.** Every `display.update()` is shown as a
   frame. Full and fast refreshes are counted and marked so refresh
   regressions show up, without trying to model ghosting.

## Non-goals (the device stays the ground truth)

- E-ink timing and ghosting, RAM and stack limits, flash and LittleFS speed,
  deep-sleep wake paths, ISR races, battery behaviour.
- Wi-Fi, OTA, Improv provisioning and loaded apps (`app_loader`) are stubbed.
  The web UI (`src/web`) is the exception: it is served on localhost (added
  after the first spike).
- Emulating the ESP32 CPU (Wokwi/QEMU style). Too slow to iterate with, and
  the panel isn't modelled there anyway.

## Plan

1. `sim/CMakeLists.txt` compiles the `.ino` and `src/**` (without `hal/`
   files that need real hardware) plus Adafruit GFX and U8g2_for_Adafruit_GFX.
2. `sim/shim/` holds fake system headers: `Arduino.h`, `Preferences.h`,
   `LittleFS.h`, `WiFi.h`, `WebServer.h`, `esp_*.h`, `heltec-eink-modules.h`
   and so on.
3. `sim/platform/` holds the fake device: framebuffer, virtual clock, GPIO
   button, filesystem, preferences, sleep.
4. `sim/main.cpp` provides the SDL window and the script runner.
5. md_twin (in the markdown-renderer branch) can later become a CLI mode of
   the same fake layer.

## Stop condition

If faking the platform turns into rewriting firmware logic, or needs firmware
edits beyond a few `#ifdef`s, stop and reassess. That would mean the seams
are in the wrong place, and a narrower tool such as md_twin is the better
investment.

## Status (first spike)

All six success criteria are met. The stop condition was not hit.

- The firmware compiles unmodified: zero lines changed under `Pala_One_2_1/`.
  The fake layer is about 2,600 lines in `sim/`. The only real friction was
  host-vs-ESP32 type widths (`long` is 32-bit on the device) and C linkage
  for ESP-IDF functions.
- It also builds unmodified against the markdown-renderer branch, which
  adds new `pure/` modules.
- Verified end to end, headless: boot, library, reader, reader menu, NVS
  persistence, page cache on LittleFS, idle timeout into deep sleep with the
  screensaver, and the wake that restores the book at the saved page, with
  RTC memory kept.
- Builds and runs on macOS (clang) and Ubuntu 24.04 (gcc). CI runs a smoke
  script (`.github/workflows/sim.yml`).

Second step: done. `sim/run.sh` builds and starts with a book preloaded,
the device sleeps when the window closes and wakes on the next start, and
the real `src/web` pages are served on localhost while the Upload screen
is open. Current state is in [STATUS.md](STATUS.md).

Next, in value order:
1. Make md_twin a mode of this simulator, so its checker runs against the
   real `ReaderScreen` and status bar.
2. Golden-image scripts for screens that change rarely (library, menus).
