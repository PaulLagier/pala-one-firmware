#!/usr/bin/env python3
"""Assemble the ESP Web Tools installer site bundle.

Reads the per-env PlatformIO build outputs plus install/ static assets and
writes a self-contained directory (default `site/`) that can be served by
any static HTTP server — locally for testing or as a GitHub Pages artifact.

Single source of truth for the bundle layout: this script is invoked both
from the deploy-installer GitHub workflow and by developers wanting to
exercise the installer page locally.

Channel layout
--------------
When `--channel <name>` is given (e.g. "stable", "dev"), the script
publishes a two-channel layout suitable for the gh-pages branch:

    site/
    ├── index.html              # landing page: pick stable or dev
    ├── connected.html          # Improv post-provisioning landing (channel-agnostic)
    └── <channel>/
        ├── index.html          # the ESP Web Tools installer page
        ├── manifest-v1_{1,2}.json   # one manifest per board
        ├── firmware-v1_{1,2}.bin    # one image per board (EN + DE inside)
        └── bootloader.bin / partitions.bin / boot_app0.bin

connected.html lives at the gh-pages root, not under a channel, because
its content is identical for stable + dev and the firmware-baked redirect
URL has no way to know which channel installed it.

The workflow uploads this to `gh-pages` with keep_files=true so the
*other* channel's directory survives untouched.

Without `--channel`, the installer files are written flat to `site/`
(the historical layout — handy for `python -m http.server site/`
during local iteration).
"""

import argparse
import json
import re
import shutil
import sys
from pathlib import Path
from typing import Optional


def require_file(p: Path) -> Path:
    if not p.is_file():
        sys.exit(f"missing: {p}\nRun `pio run` for both envs first:\n"
                 f"  pio run -e wireless-paper-v1_1\n"
                 f"  pio run -e wireless-paper-v1_2")
    return p


def find_boot_app0() -> Path:
    p = (Path.home() / ".platformio" / "packages"
         / "framework-arduinoespressif32" / "tools" / "partitions"
         / "boot_app0.bin")
    if not p.is_file():
        sys.exit(f"boot_app0.bin not found at {p}\nBuild with PIO at least "
                 f"once so the framework package is installed.")
    return p


def write_installer_bundle(out: Path, repo: Path, version: str,
                           channel: Optional[str]) -> None:
    """Populate `out` with the installer page + firmware artefacts."""
    # One image per board; each includes English and German runtime catalogs.
    boards = ["v1_1", "v1_2"]
    pio  = repo / ".pio" / "build"
    inst = repo / "install"

    out.mkdir(parents=True, exist_ok=True)

    # bootloader / partitions / boot_app0 are byte-identical across both
    # envs (same chip + partition table). Take them once from the first.
    first_env = pio / f"wireless-paper-{boards[0]}"
    shutil.copy(require_file(first_env / "bootloader.bin"), out / "bootloader.bin")
    shutil.copy(require_file(first_env / "partitions.bin"), out / "partitions.bin")
    shutil.copy(find_boot_app0(),                           out / "boot_app0.bin")

    for board in boards:
        image = require_file(pio / f"wireless-paper-{board}" / "firmware.bin")
        shutil.copy(image, out / f"firmware-{board}.bin")
        # TEMPORARY bridge: firmware older than the per-board names polls
        # manifest-<board>-<lang>.json and downloads firmware-<board>-<lang>.bin.
        # Serve the new image under those names until the last such device has
        # updated once, then delete this loop and the files on gh-pages.
        for language in ("en", "de"):
            shutil.copy(image, out / f"firmware-{board}-{language}.bin")

    # connected.html is placed by the caller — root in channel mode, alongside
    # the installer in flat local-dev mode.

    # Inject channel + version into the installer page header. The template
    # carries placeholders that get filled here so the page can show which
    # channel the user is currently on (or fall back to "local" when run
    # without --channel for local dev).
    index_html = require_file(inst / "index.html").read_text()
    index_html = index_html.replace("{{CHANNEL}}", channel or "local")
    index_html = index_html.replace("{{VERSION}}", version)
    (out / "index.html").write_text(index_html)

    for name in ("one-language.js", "language-picker.js"):
        shutil.copy(require_file(inst / name), out / name)

    for board in boards:
        data = json.loads(require_file(inst / f"manifest-{board}.json").read_text())
        data["version"] = version
        text = json.dumps(data, indent=2) + "\n"
        (out / f"manifest-{board}.json").write_text(text)
        for language in ("en", "de"):  # TEMPORARY bridge, see above
            (out / f"manifest-{board}-{language}.json").write_text(text)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--version", default="dev-local",
                        help="Version string injected into manifest JSON "
                             "(default: dev-local).")
    parser.add_argument("--out", default="site",
                        help="Output directory (default: site).")
    parser.add_argument("--channel", default=None,
                        help="Channel name (e.g. 'stable', 'dev'). When "
                             "set, the installer files are placed under "
                             "site/<channel>/ and a landing index.html is "
                             "written at site/ that links to both channels. "
                             "Omit for a flat local-dev layout.")
    args = parser.parse_args()

    if args.channel is not None and not re.fullmatch(r"[a-z0-9_-]+", args.channel):
        sys.exit(f"invalid --channel {args.channel!r}: must match [a-z0-9_-]+")

    repo = Path(__file__).resolve().parents[1]
    out  = (repo / args.out).resolve()
    inst = repo / "install"

    if args.channel:
        out.mkdir(parents=True, exist_ok=True)
        # Root landing page + Improv post-provisioning page — same content
        # regardless of which channel is being deployed, so safe to rewrite
        # on every run.
        shutil.copy(require_file(inst / "landing.html"),   out / "index.html")
        shutil.copy(require_file(inst / "connected.html"), out / "connected.html")
        bundle_dir = out / args.channel
        write_installer_bundle(bundle_dir, repo, args.version, args.channel)
        print(f"Assembled {args.channel} installer bundle -> {bundle_dir}  "
              f"(version: {args.version})")
        print(f"Landing page    -> {out / 'index.html'}")
        print(f"Connected page  -> {out / 'connected.html'}")
        for p in sorted(bundle_dir.iterdir()):
            print(f"  {args.channel}/{p.name:30s} {p.stat().st_size:>10d} bytes")
    else:
        write_installer_bundle(out, repo, args.version, None)
        # Flat local-dev mode: connected.html lives alongside the installer.
        shutil.copy(require_file(inst / "connected.html"), out / "connected.html")
        print(f"Assembled installer bundle -> {out}  (version: {args.version})")
        for p in sorted(out.iterdir()):
            print(f"  {p.name:30s} {p.stat().st_size:>10d} bytes")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
