# Agent notes

Pick the cheapest check that covers the change, and widen only before a PR.
Times are from an M-series Mac with warm caches.

| Check | Command | Time |
|---|---|---|
| One host test | `ctest --test-dir test/build -R <name>` | <1s |
| All host tests | `cmake -S test -B test/build && cmake --build test/build -j8 && ctest --test-dir test/build -j8` | ~6s warm, ~15s cold |
| Simulator, headless | `cmake -S sim -B sim/build -DPALA_SIM_SDL=OFF && cmake --build sim/build -j8`, then `sim/build/pala_sim --script sim/scripts/smoke.sim --frames /tmp/frames` | ~10s cold |
| One firmware image | `pio run -e wireless-paper-v1_2-en` | ~12s no-op, ~23s after an edit or commit, ~46s in a fresh worktree |
| Static analysis | `pio check -e wireless-paper-v1_2-en --fail-on-defect low` | ~25s |

- Build all four envs (`wireless-paper-v1_{1,2}-{en,de}`) only when board or language code changed; CI builds all four on every PR.
- Compiled objects are shared across envs, checkouts and worktrees in `~/.platformio/.build-cache` (`scripts/build_speed.py`). Set `PALA_OBJECT_CACHE=` (empty) to disable it, and delete the folder if it grows too large.
- Never add per-commit values (git hash, version, timestamps) as global build flags. They change every object's command line and force a full rebuild; route them through `src/build_info.cpp` like `scripts/build_info.py` does.
- Run parallel `pio run` invocations in separate checkouts, not in the same one: they share `.pio/build`.
