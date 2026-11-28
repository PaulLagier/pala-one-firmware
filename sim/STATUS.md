# Simulator status

Where the simulator stands, what was checked and what is open. The goal and
scope are in [GOAL.md](GOAL.md), usage is in [README.md](README.md).

## Verdict

Simulating the whole device on a laptop works and is worth keeping. The
firmware runs unmodified: zero lines changed under `Pala_One_2_1/`. The
stop condition in GOAL.md (fakes turning into firmware rewrites) was never
close, so no outside review of "should we stop" was needed.

## What exists

- **Fake platform, not a rewrite.** `sim/shim/` holds fake `Arduino.h`,
  `Preferences.h`, `LittleFS.h`, e-ink driver, ESP sleep calls and so on;
  the firmware's includes find them first. `sim/core/` implements them.
- **Four hal files replaced:** Wi-Fi, OTA, Improv provisioning, the app
  loader (`sim/core/hal_stubs.cpp`). Everything else runs as-is: the click
  classifier, battery code, sleep logic, the web routes.
- **Real reboots.** The firmware is a loadable module. Every simulated boot
  loads a fresh copy, so all globals reset like after a deep sleep, and
  `RTC_DATA_ATTR` memory is carried across, as on the ESP32.
- **Two front ends.** An SDL window on the wall clock, and a headless
  script runner on a virtual clock (`short`, `double`, `long`, `wait 2s`,
  `shot out.png`, …). `--frames DIR` saves every panel update as a PNG.
- **One command.** `sim/run.sh` builds what changed and starts the window.
  A fresh device gets the books in `sim/books/` (Pride and Prejudice).
- **Storage across restarts.** LittleFS and NVS live in `sim/data/`.
  Closing the window lets the firmware reach its idle timeout on fast
  device time and deep-sleep; the sleeping device (RTC memory, clock,
  panel) is saved to `data/deep-sleep.bin` and the next start wakes it.
- **Web UI.** A fake `WebServer` on a real TCP socket serves the firmware's
  own `src/web` routes on `localhost:8080` while the Upload screen is open.
- **CI.** `.github/workflows/sim.yml` builds the headless runner on Ubuntu,
  runs `sim/scripts/smoke.sim` and `sim/scripts/web-smoke.sh` (uploads a
  book with curl and checks it lands in `/books`).

## Verified

- Boot → library → reader → reader menu → setting kept in NVS → page cache
  written to LittleFS → 120 s idle → screensaver and deep sleep → wake back
  into the book at the saved page, with RTC memory kept.
- Power cycle (battery out and in).
- Web: home, Files, Settings and Screensavers pages render in a browser;
  a 700 KB book uploads through `/upload` and appears in the library and
  in `/files`. The panel shows "Open http://localhost:8080".
- Close the window (or SIGTERM) → deep sleep saved → next start shows the
  screensaver → a press wakes into the library.
- The markdown-renderer branch builds against the same sim unchanged
  (`-DFW_ROOT=…/Pala_One_2_1`); bold and italic render in the real reader,
  including spans across line and page breaks.
- macOS (clang) and Ubuntu 24.04 (gcc). Linux needs `-fno-gnu-unique`, or
  glibc never unloads the module and globals survive a reboot.
- The window idles cheaply (blocked in the SDL event wait).

## Findings along the way

- Markdown branch: there seems to be an extra space after an italic span on
  the first page of the test book ("*day*␣␣in"). Not investigated.
- `main` renders the preloaded Pride and Prejudice's `##` and `**` raw;
  the markdown-renderer branch formats them. A good test book for it.
- Presses in the first ~2 s after boot are discarded: `setup()` ends with
  `resetInputFrontend()`. The device should do the same; worth knowing when
  a press "does nothing" right after wake.

## Limits (the device stays the ground truth)

- E-ink ghosting, partial-refresh artefacts and real refresh speed.
  `--refresh-ms 1500,300` only gives a rough feel; the numbers are guesses.
- RAM and stack limits, heap fragmentation, flash speed.
- ISR races, the real ext0 wake path, battery readings (fixed value).
- Wi-Fi association, OTA, Improv provisioning. Web upload speed and the
  memory it takes on the device.
- Apps (`/apps/*.bin`) are ESP32-S3 machine code and can't run.

## Upkeep

When the firmware starts using a new Arduino or ESP-IDF API, the `Simulator`
CI job fails with a missing declaration; add the fake in `sim/shim/` (and
`sim/core/` if it needs behaviour). So far the whole firmware needed only
two non-trivial fixes: `long` is 32-bit on the ESP32 but 64-bit on the host
(`String::toInt()` returns `int`), and ESP-IDF functions need C linkage.

## md_twin

md_twin (markdown-renderer branch, `tools/md_twin`) was the right idea but
re-implements the reader's page drawing, so it can drift from the firmware.
Its checker is valuable (it catches bugs a person clicking through won't).
Plan: make it a mode of this simulator so it checks the real `ReaderScreen`
and status bar.

## Next steps

1. Fold md_twin into the sim.
2. Golden-image scripts for screens that rarely change.
3. Maybe: a key in the window that opens the Upload screen and the
   browser in one go.

Done: web pages on localhost, `sim/run.sh` with a preloaded book, storage
and sleep kept across restarts.
