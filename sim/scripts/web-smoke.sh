#!/usr/bin/env bash
# Serves the firmware's web pages from the simulator and checks them with
# curl: the home page, a book upload and the file list.
#
#   sim/scripts/web-smoke.sh [path/to/pala_sim]
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
sim="${1:-$here/build/pala_sim}"
port="${PALA_SIM_HTTP_PORT:-8099}"
work="$(mktemp -d)"
trap 'kill "$pid" 2>/dev/null || true; rm -rf "$work"' EXIT

PWD_START="$PWD"
cd "$work"
"$sim" --quiet --data "$work/data" --http-port "$port" \
  --script "$here/scripts/web.sim" 2>"$work/sim.log" &
pid=$!

base="http://127.0.0.1:$port"
for _ in $(seq 1 100); do
  curl -fsS -o /dev/null "$base/" 2>/dev/null && break
  sleep 0.2
done

fail() { echo "web smoke: $*" >&2; cat "$work/sim.log" >&2
  cp "$work/upload-screen.png" "$PWD_START/" 2>/dev/null || true; exit 1; }
curl -fsS "$base/" | grep -q '<html' || fail "home page"
for i in $(seq 1 300); do echo "Line $i of a book uploaded over HTTP."; done > "$work/upload.txt"
curl -fsS -F "file=@$work/upload.txt;filename=upload.txt" "$base/upload" | grep -q '"ok":true' || fail "upload"
[ -f "$work/data/fs/books/upload.txt" ] || fail "uploaded book not in storage"
# The firmware normalises text on upload, so compare content, not bytes.
grep -q 'Line 300 of a book uploaded' "$work/data/fs/books/upload.txt" || fail "uploaded book is incomplete"
curl -fsS "$base/api/bootstrap" | grep -q '"ok":true' || fail "bootstrap"
curl -fsS "$base/api/library" | grep -q 'upload' || fail "library api does not show the book"
echo "web smoke: ok"
