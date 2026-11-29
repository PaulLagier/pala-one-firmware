#!/usr/bin/env python3
"""Single-source-of-truth firmware & release tag helper for the `-lf` fork."""
import argparse
import re
import subprocess
import sys
from pathlib import Path

STABLE_TAG_RE = re.compile(r"^v\d+\.\d+(?:\.\d+)?-lf(?:\.\d+)?$")


def is_stable_tag(version: str) -> bool:
    """Return True when `version` matches the fork's stable `-lf` tag scheme."""
    return bool(STABLE_TAG_RE.fullmatch(version))


def format_fw_version(raw: str) -> str:
    """Insert `-lf` into a `git describe` string unless it already carries it."""
    if not raw:
        return ""
    if re.search(r"-lf(?:$|-|\.)", raw):
        return raw
    match = re.match(r"^(.*?)(-\d+-g[0-9a-f]+(?:-dirty)?)$", raw)
    if match:
        return f"{match.group(1)}-lf{match.group(2)}"
    if raw.endswith("-dirty"):
        return f"{raw[:-6]}-lf-dirty"
    return f"{raw}-lf"


def git_fw_version(repo_dir: Path, dirty: bool = True) -> str:
    """Compute the `-lf` firmware version from `git describe` in `repo_dir`."""
    cmd = ["git", "describe", "--tags", "--always"]
    if dirty:
        cmd.append("--dirty")
    try:
        out = subprocess.check_output(cmd, stderr=subprocess.DEVNULL, cwd=str(repo_dir))
    except (subprocess.CalledProcessError, OSError):
        return ""
    return format_fw_version(out.decode().strip())


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--no-dirty",
        action="store_true",
        help="Omit `--dirty` when querying git describe.",
    )
    parser.add_argument(
        "--check-stable",
        metavar="VER",
        help="Exit 0 iff VER matches the stable `-lf` tag format.",
    )
    args = parser.parse_args()

    if args.check_stable is not None:
        if is_stable_tag(args.check_stable):
            return 0
        print(
            f"error: {args.check_stable!r} is not a valid stable -lf tag "
            f"(expected e.g. v3.2.0-lf or v3.2.0-lf.1)",
            file=sys.stderr,
        )
        return 1

    version = git_fw_version(
        Path(__file__).resolve().parents[1], dirty=not args.no_dirty
    )
    if not version:
        print("error: could not resolve firmware version from git", file=sys.stderr)
        return 1
    print(version)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
