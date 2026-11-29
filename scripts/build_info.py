import os
import subprocess
import sys
from pathlib import Path

Import("env")  # noqa: F821 — provided by PlatformIO at script-load time

_scripts_dir = str(Path(env["PROJECT_DIR"]) / "scripts")  # noqa: F821
if _scripts_dir not in sys.path:
    sys.path.insert(0, _scripts_dir)

from version import format_fw_version  # noqa: E402


def _git(*args):
    try:
        out = subprocess.check_output(
            ["git", *args],
            stderr=subprocess.DEVNULL,
            cwd=env["PROJECT_DIR"],  # noqa: F821
        )
        return out.decode().strip()
    except Exception:
        return ""


def build_id():
    sha = _git("rev-parse", "--short", "HEAD")
    if not sha:
        return None
    dirty = "-dirty" if _git("status", "--porcelain") else ""
    return sha + dirty


def fw_version():
    # `git describe --tags --always --dirty`:
    #   tagged commit       -> "v3.0"
    #   N commits past tag  -> "v3.0-3-gabc1234"
    #   no tags in history  -> "abc1234"   (just the sha, via --always)
    #   uncommitted changes -> "...-dirty"
    #
    # Letting git describe own the version string means a tag push is the
    # one place a maintainer has to bump anything — no more forgetting to
    # edit config.h alongside the release. The CI workflow needs
    # `fetch-depth: 0` on actions/checkout so tags are visible.
    return format_fw_version(_git("describe", "--tags", "--always", "--dirty")) or None


defines = []
sha = build_id()
if sha:
    defines.append(("BUILD_GIT_HASH", env.StringifyMacro(sha)))  # noqa: F821
    print(f"build_info.py: BUILD_GIT_HASH={sha}")
else:
    # No git checkout (zip download, CI without history, etc.). Force
    # DEBUG_BUILD=0 so the library-screen header shows plain "Pala One"
    # instead of "Pala One unknown".
    defines.append(("DEBUG_BUILD", 0))
    print("build_info.py: git unavailable, forcing DEBUG_BUILD=0")

ver = fw_version()
if ver:
    defines.append(("FW_VERSION", env.StringifyMacro(ver)))  # noqa: F821
    print(f"build_info.py: FW_VERSION={ver}")
else:
    # No git available — build_info.cpp's fallback "dev-lf" wins. Same
    # situations as above (zip download, etc.).
    print("build_info.py: git unavailable, leaving FW_VERSION to build_info.cpp fallback")


# The stable release workflow sets PALA_DEBUG_BUILD=0 to hide the git hash
# from the library-screen header.
if os.environ.get("PALA_DEBUG_BUILD"):
    defines = [d for d in defines if d[0] != "DEBUG_BUILD"]
    defines.append(("DEBUG_BUILD", int(os.environ["PALA_DEBUG_BUILD"])))
    print(f"build_info.py: DEBUG_BUILD={os.environ['PALA_DEBUG_BUILD']}")

# These values change with every commit and with every clean/dirty switch.
# A global define would change the command line of all ~290 objects
# (framework and libraries included) and force a full rebuild each time, and
# it would defeat build_cache_dir. Only build_info.cpp needs them.
def _with_build_info(env, node):
    return env.Object(node, CPPDEFINES=list(env.get("CPPDEFINES", [])) + defines)


env.AddBuildMiddleware(_with_build_info, "*/src/build_info.cpp")  # noqa: F821
