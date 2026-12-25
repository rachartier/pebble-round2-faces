#!/usr/bin/env bash
set -euo pipefail

if [ $# -lt 1 ]; then
  echo "Usage: $0 <horizon|billet|rappel|colonnes> [--screenshot [path]]" >&2
  exit 1
fi
FACE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../$1" && pwd)"
shift
PEBBLE_BIN="${PEBBLE_BIN:-pebble}"

cd "$FACE_DIR"
"$PEBBLE_BIN" build

if [ "${1:-}" = "--screenshot" ]; then
  OUT_PATH="${2:-preview.png}"
  export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}"
  "$PEBBLE_BIN" kill >/dev/null 2>&1 || true
  "$PEBBLE_BIN" install --emulator gabbro
  sleep 2
  "$PEBBLE_BIN" screenshot "$OUT_PATH" --emulator gabbro --no-open --scale 2
  "$PEBBLE_BIN" kill >/dev/null 2>&1 || true
  echo "Saved $OUT_PATH"
  exit 0
fi

"$PEBBLE_BIN" install --emulator gabbro --logs
