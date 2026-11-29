<img width="1892" height="1053" alt="palaOne" src="https://github.com/user-attachments/assets/0fdef5ba-eabd-4b71-9a0c-4c1dc78a4bee" />

# pala-one-firmware
Pala One — A tiny E-Ink reader project by Paul Lagier

The goal of the project was to create a simple, distraction-free reading device that feels minimal, portable and easy to build while still looking and behaving more like a real product than a typical DIY electronics project.

This repository contains the firmware source code for the project.

Additional files such as:
- STL files
- STEP files
- assembly guides
- printable files
- project downloads

are available separately via Ko-fi:

https://ko-fi.com/s/e14ed892ea


## Install (no toolchain needed)

[Web Installer](https://kasulio.github.io/pala-one-firmware/)

The easiest way to flash a board is via the web installer. Plug your Heltec Wireless Paper into a desktop computer running Chrome, Edge, or Opera, then open the installer page and pick a channel:

- **Stable** ([`/stable/`](https://kasulio.github.io/pala-one-firmware/stable/)) — [latest tagged release](https://github.com/kasulio/pala-one-firmware/releases/latest). Use this unless you have a reason not to.
- **Development** ([`/dev/`](https://kasulio.github.io/pala-one-firmware/dev/)) — builds automatically from `main`; may contain unreleased changes. It can match Stable right after a release tag.

Each channel page lists both display revisions (V1.1 / V1.2) and EN/DE initial-default images. Every image contains EN and DE runtime languages. Pick your board, install, close the dialog and apply your preferred language with **Apply language over USB**; its initial selection follows the browser language. Reader web settings can also change the language. Leave the installer’s erase option disabled to retain stored content with the unchanged partition layout. Back up content before migrating another layout or rolling back.

Alternatively, use the [Pala online flasher](https://flasher.paullagier.com/) with your Pala One access code. Select **Pala One** and the board revision printed on your PCB. The GitHub installer above remains available without an access code.

The shared firmware captures intentional input during wake, avoids an extra
V1.2 warm-start clear and prepares the next page while idle. Large books use a
bounded page window rather than stopping at 10000 pages. Saved reading positions
remain canonical byte offsets. Each release includes board-specific downloads,
English installation instructions, source provenance and SHA-256 checksums.

Browser book uploads reject an existing destination with HTTP 409, including collisions after filename sanitization or shortening. Rename the incoming file or explicitly remove the old book before uploading a replacement. A rejected upload preserves the existing book, progress, bookmarks and page cache.

## Storage recovery

If storage cannot be mounted, boot stops at a recovery screen instead of
formatting automatically. **Try again** retries the mount without erasing;
**Help** explains the alternatives. A blank, never-initialized device also uses
this screen for its first storage initialization. USB language choices
can already be saved while this screen is shown.

To initialize storage, select **Erase storage**, switch from the default
**Cancel** to **Continue**, then on the final warning switch from **Cancel** to
**Erase storage** and hold the button. A double click cannot perform the final
erase; a triple click returns to the safe menu. Release the button between
steps. If locked, use the configured unlock gesture before using recovery.

Erasing deletes all books and files in storage, while device settings in NVS
are kept. If files matter, try again or reflash compatible firmware before
choosing erase. Recovery rechecks the mount immediately before formatting and
keeps the files if the volume has become readable. Normal menus and wireless
services start only once storage mounts successfully.

## Board Versions

There are currently two supported Heltec Wireless Paper versions:
- `Heltec V1.1`
- `Heltec V1.2`

The board version is usually printed on the back of the PCB.

Pick your board's revision in the build step below — either by uncommenting the matching `#define` at the top of `Pala_One_2_1/Pala_One_2_1.ino` (Arduino IDE), or by selecting the matching env (PlatformIO).

## Wi-Fi Setup

Out of the box, the device supports a SoftAP captive portal that can be used to upload books and adjust settings. The device can also be configured to connect to a single WiFi network via one of
two methods: Improv WiFi provisioning via USB; or, the Web UI.

### Configuring using Improv

USB provisioning keeps the reader awake for up to five minutes after the latest host traffic. An idle USB connection or charging cable does not disable automatic sleep indefinitely. Wake the reader before starting setup if it has already slept. Wi-Fi association is advanced between normal input-loop iterations, with a 30-second timeout; failed or cancelled attempts do not replace saved credentials.

The firmware supports **Improv Serial** Wi-Fi provisioning ([improv-wifi.com](https://www.improv-wifi.com)) over the USB-CDC port, using a [vendored serial subset](Pala_One_2_1/src/third_party/improv/README.md) of [`jnthas/Improv-WiFi-Library`](https://github.com/jnthas/Improv-WiFi-Library). The same bounded parser is compiled by Arduino IDE and PlatformIO; no separate Improv library installation is required. When the board is plugged into a computer, a browser can hand it Wi-Fi credentials directly — the [web installer](https://kasulio.github.io/pala-one-firmware/) offers **Connect to Wi-Fi** when provisioning is available and can then redirect to `connected.html`.

Up to **4 Wi-Fi networks** can be saved. When entering **Upload** or **Firmware Update**, the reader scans when multiple networks are saved, tries matching networks in strongest-signal order, and promotes the connected network for faster reconnects next time. If none are saved (or joining fails) it falls back to the built-in SoftAP at `192.168.4.1` (password: `palaread`), showing a scannable Wi-Fi or URL QR code on the e-ink screen.

### Configuring using Web UI

On the **Settings → Wi-Fi** tab of the device's Web UI, you can save up to 4 Wi-Fi networks (SSID and optional password) or remove individual saved networks. On the next **Upload** or **Firmware Update** session, the device connects to the strongest available saved network before falling back to SoftAP mode (tapping the button while connecting also switches straight to the hotspot).

Note: The Web UI and Backup exports never expose stored Wi-Fi passwords back to the browser.

## Customization

### Click behaviours

The firmware supports a customizable action system across every screen. You can bind *any* **action** (e.g. next, previous, menu/select, home, bookmark, lock, rotate screen, dark mode) to any **gesture** in the Web UI under **Settings → Controls**.

| **Action** | Main menu effect | Submenu effect | Reading | Locked | Default **gesture** binding |
|------------|------------------|----------------|---------|--------|-----------------------------|
| NEXT       | Next item        | Next item      | Next page | / | Short click |
| PREV       | Previous item    | Previous item  | Previous page | / | Double click |
| HOME       | Go to first item | Back / Home    | Go to main menu | / | Triple click |
| DARK MODE  | Toggle dark mode | Toggle dark mode | Toggle dark mode | / | Quadruple click |
| OK (MENU)  | Select / Open    | Interact / Toggle | Book menu | / | Long press |
| LOCK       | Lock             | Lock           | Lock | Unlock | Very long press |
| BOOKMARK   | /                | /              | Bookmark page | / | Click + Hold |
| ROTATE     | Flip screen 180° | Flip screen 180° | Flip screen 180° | / | Unassigned |

Quadruple click toggles **Dark mode** out of the box and can be reassigned to any action (or unassigned) in **Settings → Controls**. **Device** displays the currently active gesture bindings.

### Main menu

You can use the web UI to hide and rearrange the entries of the complete main menu. The book and folder items will remain at the top of the main menu while all the others can be customized.

Note that the "Upload" item cannot be hidden as this would make it impossible to further interact with the Pala One from an external device.


### Browser reading and screensaver settings

Browser settings include a Full/Minimal/Hidden reading status bar, lock-badge visibility
and optional bookmark-action toggling. Toggling is off by default: when enabled,
repeating the bookmark action removes a unique bookmark on the displayed page;
ambiguous matches are preserved.

The screensaver editor accepts normal images and existing 3904-byte `.bin` files,
with clockwise 90-degree rotation. The main download button saves a standard BMP
image; the separate **BIN** link retains the raw format for backups and direct
slot uploads. Both formats can be reopened in the editor.

## OTA firmware updates

Once the device has Wi-Fi credentials stored (see [Wi-Fi Setup](#wi-fi-setup)), firmware updates can be installed wirelessly — no USB cable, no computer required.

### How to update

1. Open **Firmware Update** in the library menu.
2. The device connects to your home network automatically.
3. Select a channel with **1×** press:
   - `[x] Stable` — latest tagged release. 
   - `[ ] Dev` — latest development build; may contain new features or instabilities.
4. Navigate to **[ Check for update ]** with **1×** and confirm with **2×**.
   The device probes the update server, fetches the manifest, and compares the remote version against the installed one.
5. If an update is available, **[ Install update ]** appears. Navigate to it with **1×** and confirm with **2×**.
   The binary streams directly into the idle OTA partition (~5–30 s depending on your network).
6. When flashing is complete, press **2×** to reboot into the new firmware.

### Requirements

- Wi-Fi credentials must be provisioned first (see [Wi-Fi Setup](#wi-fi-setup)). If none are stored the screen shows *"No Wi-Fi credentials — setup via web installer"*.
- **Device** ([`/stable/`](https://kasulio.github.io/pala-one-firmware/stable/) or **Dev** [`/dev/`](https://kasulio.github.io/pala-one-firmware/dev/)) — ensure the device can reach `kasulio.github.io` over HTTPS. A local network without internet access will be reported as *"Cannot reach update server"*.

## Notes

> [!WARNING]
> Charging status and battery level are estimated using an unreliable method due to hardware limitations. The battery icon and related indicators are only a guideline and may be inaccurate.


## Language

Every firmware image includes German and English. Change the reader
language in web settings or the installer's USB language
setup. The selection persists across sleep and firmware updates; it does not
change book content or reading preferences.

The four PlatformIO leaf environments compile EN/DE initial defaults per board.
`LANG_EN` and `LANG_DE` choose only the initial
fallback on a device without a saved language. Arduino IDE users choose the
fallback in `src/lang/default_language.h`, shared by every translation unit.
Board selection remains separate; V1.1 and V1.2 keep their existing display drivers.

Canonical strings live in `src/lang/catalogs/*.json`. The generator validates
both catalogs, native/JavaScript placeholders and quoting before emitting
the firmware tables. New translations use the catalogs, not another firmware
environment. See [Runtime languages](docs/RUNTIME-LANGUAGES.md) for generation,
UTF-8 font coverage, memory behavior and protocol details.

Body, bold and toast fonts cover the native English/German interface and Markdown/text reading.
Small fixed fonts remain for ASCII status/build information. Compact reader
line metrics grow only for glyphs present on the current page; geometry changes
invalidate the old page-offset cache while retaining canonical byte positions.


## Web UI theme

The browser-side configuration UI ships with a light palette and a dark palette and a per-page toggle button in the header. The toggle's choice is stored in the browser's `localStorage` (`palaTheme`), so each device that connects to the captive portal remembers its own preference — there is no server-side persistence.

Out of the box, a first visit defaults to **light**. To change the firmware default (e.g. so a freshly connected device lands in dark mode), pick one of `WEB_THEME_LIGHT` / `WEB_THEME_DARK` at build time, mirroring the language flow:

- **Arduino IDE** — uncomment one of `WEB_THEME_LIGHT` / `WEB_THEME_DARK` near the top of `Pala_One_2_1/Pala_One_2_1.ino` (beneath the language block).
- **PlatformIO** — add `-D WEB_THEME_DARK` to your env's `build_flags` if you want dark as the default; otherwise leave it alone.

The build-time default only affects the *first* visit from a given browser — once the toggle is used, the localStorage choice wins from then on.

## Device lock

The device can be locked to stop accidental input (page turns, menu, navigation) while it rests in a bag or pocket. The locked state is persisted to NVS (`cfg_locked`), so a device that fully powers down comes back locked.

Locking is a remappable button action. Configure gesture bindings in the web UI under **Settings → Controls**. Out-of-box hold defaults:

- **Long press** → Menu / Select
- **Very-long press** (≥ 1.5 s) → Lock device
- **Click-hold** → Bookmark

Unlock using any gesture assigned to **Lock device**. Unrelated gestures do not unlock the reader; if no gesture is assigned to Lock (e.g. after automatic locking), Long / Very-long / Click-hold unlock as a safe fallback. Saved bindings are loaded before storage recovery, and wake input preserves click-hold sequences. While locked, the sleep screen shows a small padlock badge in the top-right corner by default; its visibility can be changed in browser settings.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for formatting, compatibility and validation guidelines.

If you improve the firmware, add features or fix bugs, feel free to open a pull request.
Please clearly mention:
- which board version(s) you tested on (V1.1, V1.2, or both)
- what was changed
- how it was tested


## Building the firmware

The same sources build under either toolchain.

### PlatformIO (recommended)

1. Install [PlatformIO Core](https://platformio.org/install/cli) (CLI) or the PlatformIO IDE extension for VS Code.
2. From the repo root:
   ```
   pio run -e wireless-paper-v1_2-en -t upload    # V1.2 panel, English
   pio run -e wireless-paper-v1_2-de -t upload    # V1.2 panel, German
   pio run -e wireless-paper-v1_1-en -t upload    # V1.1 panel, English
   pio run -e wireless-paper-v1_1-de -t upload    # V1.1 panel, German
   ```
3. Serial monitor:
   ```
   pio device monitor
   ```

All four environments share libraries and the partition table via `platformio.ini`. The PIO build also runs `scripts/build_info.py` to inject:

- `FW_VERSION` from `git describe --tags --always --dirty` (e.g. `v3.1.8`, `v3.1.8-3-gabc1234`, `…-dirty`)
- `BUILD_GIT_HASH` from the current short SHA

Only `Pala_One_2_1/src/build_info.cpp` sees these values, so a new commit recompiles that one file instead of the whole firmware. Set `PALA_DEBUG_BUILD=0` to hide the hash from the library-screen header, as stable releases do. Outside CI, `scripts/build_speed.py` shares compiled objects across envs, checkouts and worktrees in `~/.platformio/.build-cache` (`PALA_OBJECT_CACHE` overrides the path; empty disables it); delete that folder if it grows too large. See [AGENTS.md](AGENTS.md) for the fastest commands per kind of change.

### Arduino IDE 2 (outdated)

1. Install the **esp32 by Espressif Systems** board package (Boards Manager) and select the **Heltec WiFi LoRa 32 V3** board.
2. Install these libraries via Library Manager (or by URL):
   - [`heltec-eink-modules`](https://github.com/todd-herbert/heltec-eink-modules) (todd-herbert fork)
   - **Adafruit GFX Library** (Adafruit)
   - **U8g2_for_Adafruit_GFX** (olikraus)
   - Improv Serial — [bundled source and attribution](Pala_One_2_1/src/third_party/improv/README.md); no external Improv library installation is needed
3. Open `Pala_One_2_1/Pala_One_2_1.ino`. Uncomment exactly one of `BOARD_V1_1` / `BOARD_V1_2` at the top.
4. Tools → Partition Scheme → **Custom** (the sketch ships its own `partitions.csv`).
5. Verify / Upload.

Arduino IDE / host-test builds skip the script and fall back to `"dev"` and `"unknown"` respectively — those toolchains are for developer iteration; releases go through the PIO + tagged-CI flow where the real values get injected.


### Web Installer site (channels & CI)

The [web installer](https://kasulio.github.io/pala-one-firmware/) is published to the `gh-pages` branch by [`.github/workflows/deploy-installer.yml`](.github/workflows/deploy-installer.yml). Two channels live side-by-side and never overwrite each other:

| Trigger                       | Channel  | URL path     | `DEBUG_BUILD` | Manifest version |
|-------------------------------|----------|--------------|---------------|------------------|
| push to `main`                | `dev`    | `/dev/`      | `1` (git hash visible on device) | `vX.Y.Z-lf-N-gSHA` |
| tag `v*`                      | `stable` | `/stable/`   | `0` (clean UI) | `vX.Y.Z-lf` |
| `workflow_dispatch`           | choose   | matches      | depends on channel | `git describe` |

Merges to `main` automatically update `/dev/`. Tagging is the explicit release event for `/stable/`, so `/stable/` never carries an arbitrary mid-release snapshot and always shows a clean release tag (`git tag vX.Y.Z-lf && git push origin vX.Y.Z-lf`).

Every run rebuilds the channel it owns and publishes only the corresponding `gh-pages/<channel>/` subdirectory (the workflow uses `keep_files: true`, so the other channel's directory is preserved). A small landing page at the gh-pages root links to both — it is republished on every run with identical content, so the cross-write is safe. The Improv post-provisioning `connected.html` also lives at the gh-pages root (its content is channel-agnostic and the URL is baked into the firmware).

Source HTML/manifests live in `install/` on the normal branches. The `gh-pages` branch is fully generated; do not edit it by hand.


#### Local development

To iterate on the installer page (HTML, Improv Serial provisioning flow, manifest tweaks) without CI:

1. Build all four leaf envs at least once so the firmware bins exist:
   ```
   pio run -e wireless-paper-v1_1-en
   pio run -e wireless-paper-v1_1-de
   pio run -e wireless-paper-v1_2-en
   pio run -e wireless-paper-v1_2-de
   ```
2. Assemble the bundle. Two layouts are supported:
   ```
   python scripts/assemble_site.py                       # flat layout in site/
   python scripts/assemble_site.py --channel dev         # site/index.html + site/dev/
   ```
3. Serve it. Web Serial works on `localhost` without HTTPS:
   ```
   python -m http.server 8000 --directory site
   ```
4. Open <http://localhost:8000> in Chrome, Edge, or Opera. With `--channel`, the landing page is served; without, the installer is served directly.

Optional flags: `--version <string>` to label the manifest, `--out <dir>` to write somewhere other than `site/`. The channel-aware layout produced locally is bit-identical to what the workflow uploads to `gh-pages`.

## Codebase layout

```
Pala_One_2_1/
├── Pala_One_2_1.ino     # Sketch entry: board selection + setup()/loop()
├── partitions.csv       # ESP32 partition table
└── src/                 # Firmware modules
    ├── config.h         # Compile-time constants
    ├── state.{h,cpp}    # Globals (display, WiFi server, prefs)
    ├── pure/            # Pure C++, no Arduino headers — host-testable
    ├── hal/             # Hardware adapters (display, battery, input)
    ├── storage/         # KV store + on-disk persistence
    ├── ui/              # Screens, fonts, sleep, toasts, widgets
    │   └── screens/     # One file per screen
    └── web/             # Captive-portal HTTP server (route groups)
docs/                    # Architecture notes + refactor journal
scripts/                 # PlatformIO pre-build helpers
test/                    # Host-side CMake unit tests for pure/ + storage/
install/                 # ESP Web Tools installer page (deployed to GitHub Pages by CI)
archive/                 # Past firmware revisions, kept for reference
```

The intent of the layering is **pure → storage → hal → ui**: pure modules never include `Arduino.h`, so they compile into the host test build verbatim. Storage adds an on-disk persistence shim behind `KeyValueStore`, hal isolates the hardware, and the UI sits on top.

### Include style

Firmware sources include each other by the full path from the sketch root, e.g. `#include "src/hal/display.h"`, not the shorter `#include "hal/display.h"`.

This is to stay compatible with Arduino IDE. The IDE recursively compiles files inside the `src/` subfolder of a sketch, **but does not add `src/` to the compiler's include path** — only the sketch folder root is on it. So `#include "config.h"` from a file at sketch root fails (the file actually lives at `src/config.h`), whereas `#include "src/config.h"` resolves correctly. PlatformIO is happy either way; we picked the Arduino-IDE-compatible form so the same `#include` lines work in both build systems with no extra `-I` flags.

## Host-side tests

Pure modules and KV-backed storage have host-side unit tests under [`test/`](test/). They build with CMake and run on your laptop — no board required.

See [test/README.md](test/README.md) for prerequisites (CMake + a C++17 compiler) and per-platform setup / run instructions for Windows, Linux, and macOS.


## Features

- TXT, Markdown (`.md`), EPUB browser conversion, and packed `.pbt` / `.md.pbt` book support
- Persistent **Continue Reading** shortcut pinned at the top of the library
- E-Ink **Dark Mode** (white text on black panel, on-device & web UI)
- Adjustable font size and line spacing
- Bionic reading mode
- Reading progress saving + **JSON Backup & Restore** (settings, progress, bookmarks)
- Bookmarks (on-device and over the web UI)
- In-book text search (web UI)
- Device lock (see [Device lock](#device-lock))
- Unified customizable button gestures
- Custom screensavers with rotation slots, image rotation, BIN import and BMP/BIN downloads
- Adjustable idle sleep timeout
- Up to 4 saved Wi-Fi networks with signal ranking, Improv USB provisioning, QR code connect/URL on Upload screen, and captive-portal E-Ink SPA Web UI
- OTA firmware updates over Wi-Fi (see [OTA firmware updates](#ota-firmware-updates))
- Deep sleep mode
- USB-C charging
- Lightweight portable design
- Open-source firmware


## Community & Modifications

Community improvements, forks and firmware modifications are welcome.
If you build your own version or improve the project, feel free to share it with the community.

## License & Copyright

The firmware in this repository is provided for personal and educational use.

Please do not:
- reupload paid project files
- redistribute complete download packages
- resell the project files
- commercially redistribute modified versions of paid assets

The design, branding, documentation and paid project assets remain copyright © Paul Lagier.

---

Created by Paul Lagier
