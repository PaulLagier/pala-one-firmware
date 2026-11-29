Import("env")  # noqa: F821 — provided by PlatformIO at script-load time

import atexit
import os
from pathlib import Path

# Shared object cache for every env, checkout and worktree on this machine.
# Not `build_cache_dir` in platformio.ini: with that option PlatformIO also
# moves the SCons signature DB into the shared folder, where parallel builds
# from several worktrees race on one file and a cached .pio/build in CI loses
# its signatures. CI caches .pio/build per env instead.
cache_dir = os.environ.get("PALA_OBJECT_CACHE", "~/.platformio/.build-cache")
if not os.environ.get("CI") and cache_dir:
    cache_dir = os.path.expanduser(cache_dir)
    os.makedirs(cache_dir, exist_ok=True)
    env.CacheDir(cache_dir)  # noqa: F821


# PlatformIO's converter preprocesses the sketch through a random temp file,
# so the generated .ino.cpp differs on every run and forces a recompile and
# relink even when nothing changed. Pala_One_2_1.ino is plain C++ (it includes
# Arduino.h and declares before use; sim/ compiles it as-is), so a stable copy
# is enough.
def _convert_ino_to_cpp(env):
    nodes = env.FindInoNodes()
    if not nodes:
        return
    ino = Path(nodes[0].get_abspath())
    out = ino.with_name(ino.name + ".cpp")
    out.write_text(f'#line 1 "{ino}"\n' + ino.read_text(encoding="utf-8"), encoding="utf-8")
    atexit.register(lambda: out.unlink(missing_ok=True))


env.AddMethod(_convert_ino_to_cpp, "ConvertInoToCpp")  # noqa: F821
