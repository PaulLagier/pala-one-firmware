#!/usr/bin/env bash
# Build the simulator (only what changed) and start it.
#
#   sim/run.sh                 the window, with the device's storage in sim/data
#   sim/run.sh --reset         start from a factory-fresh device
#   sim/run.sh --script f.sim  headless; any other pala_sim option works too
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
build="$here/build"

if [ ! -f "$build/CMakeCache.txt" ]; then
  cmake -S "$here" -B "$build" ${PALA_SIM_CMAKE_ARGS:-}
fi
jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"
log="$build/last-build.log"
echo "[sim] building (log: $log)" >&2
if ! cmake --build "$build" -j "$jobs" >"$log" 2>&1; then
  grep -E 'error|Error' "$log" | head -40 || tail -40 "$log"
  echo "[sim] build failed; full log: $log" >&2
  exit 1
fi

exec "$build/pala_sim" "$@"
