# md_twin — off-device renderer twin

Renders `.md` / `.txt` books with the firmware's own `paginator.cpp`,
`font.cpp`, `text.cpp` and markdown code, but on your laptop. The display, file
system and preferences are replaced by the small shims in [`shim/`](shim/).
Pixels match the device's 250×122 screen, because the same u8g2 fonts and
drawing code produce them.

It does three things:

- **HTML reader.** A self-contained page with the book's pages as bitmaps. One
  "device button" behaves like the real one: click = next page (Short),
  double-click = previous page (Double). Arrow keys work too. Each page shows
  its markdown source and any checker findings.
- **PNG export.** Selected pages, scaled ×3, for bug reports.
- **Checker.** For every visible glyph, compares the face used when drawing
  page by page with the face from resolving the whole paragraph with no line or
  page breaks. It also seeks to 5,000 random offsets and checks that the
  markdown stream returns the same bytes and style as a front-to-back read.
  Exit code 1 on any mismatch.

## Build

Needs CMake 3.13+ and a C++17 compiler. It also needs the `U8g2_for_Adafruit_GFX`
sources, which PlatformIO downloads on the first `pio run -e wireless-paper-v1_2`.

```bash
cmake -S tools/md_twin -B tools/md_twin/build
cmake --build tools/md_twin/build -j
```

Pass `-DU8G2_DIR=/path/to/U8g2_for_Adafruit_GFX/src` if `.pio/` lives
elsewhere, for example in another checkout.

## Use

```bash
T=tools/md_twin/build/md_twin
$T book.md --check --sizes all                 # checker, sizes 8/10/12/14
$T book.md --html book.html                    # whole book as an HTML reader
$T book.md --find "**she found" --around 2 --html bug.html
$T book.md --size 12 --pages 64-66 --png pages.png
MD_TWIN_TRACE=1 $T small.md --png out.png      # log every print: x, y, face, text
```

Layout options mirror the reader settings: `--size`, `--gap 0..4`, `--half`
(half-height paragraph gaps), and `--status full|minimal|hidden`. A whole
novel's HTML is about 20 MB, so use `--pages` / `--find` for anything you
want to share.

## Comparing with an older renderer

`export_legacy.sh` exports the sketch folder at any commit. Build it with
`MD_TWIN_LEGACY=ON` for revisions before `md_stream.h` existed (v2, `45e3fe7`):

```bash
tools/md_twin/export_legacy.sh 45e3fe7 /tmp/v2
cmake -S tools/md_twin -B /tmp/v2-build -DFW_ROOT=/tmp/v2/Pala_One_2_1 -DMD_TWIN_LEGACY=ON
cmake --build /tmp/v2-build -j
```

In legacy mode the checker's reference is the v2 lexer applied to whole source
lines. It then measures break-dependent drift only, not markdown correctness.

## Limits

- It covers the body text only. The status bar, menus and e-ink refresh are
  not drawn.
- The page table comes from repeated `drawPageAt` calls, as the reader builds
  it. The on-disk page cache is stubbed out.
