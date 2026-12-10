#!/usr/bin/env bash
# Capture the phone app into docs/beta/android.png, the picture in the README
# and in the release body.
#
# The app must be open on an emulator or a phone, in landscape. When nothing
# answers on the stand port, the virtual stand is started for the shot and
# stopped again afterwards, so the phone shows live traces. A capture without
# a green link dot is thrown away and the old picture stays; the release then
# goes on with the picture it had.
#
#   make phone-shot
#   ADB=/path/to/adb make phone-shot
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

OUT=docs/beta/android.png
PORT=${PHONE_PORT:-8731}
ADB=${ADB:-${ANDROID_HOME:-C:/Android/Sdk}/platform-tools/adb.exe}
if [ ! -x "$ADB" ]; then
    ADB=$(command -v adb || true)
fi
if [ -z "$ADB" ] || ! "$ADB" get-state >/dev/null 2>&1; then
    echo "phone-shot: no emulator or phone attached; keeping $OUT" >&2
    exit 0
fi

STAND=
TMP=
cleanup() {
    [ -n "$TMP" ] && rm -f "$TMP"
    if [ -n "$STAND" ]; then
        kill "$STAND" 2>/dev/null || true
        wait "$STAND" 2>/dev/null || true
    fi
}
trap cleanup EXIT

stand_up() {
    curl -sf -m 1 "http://127.0.0.1:$PORT/api/v1/info" >/dev/null 2>&1
}

# A usable shot: a PNG in landscape, with the green link dot at the top left.
usable() {
    python - "$1" <<'PY'
import struct
import sys

path = sys.argv[1]
data = open(path, "rb").read()
if len(data) < 1024 or data[:8] != b"\x89PNG\r\n\x1a\n":
    sys.exit(1)
width, height = struct.unpack(">II", data[16:24])
if width <= height:
    sys.exit(1)
# The link dot sits just left of "verbonden" in the top bar. Without a link
# the bar is grey there, so a count of green pixels in that strip separates
# them. Pillow is not needed at build time; without it the size check is all.
try:
    from PIL import Image
except ImportError:
    sys.exit(0)
raw = Image.open(path).convert("RGB").crop((0, 0, 120, 100)).tobytes()
green = sum(
    1
    for index in range(0, len(raw), 3)
    if raw[index + 1] > 150 and raw[index] < 140 and raw[index + 2] < 180
)
sys.exit(0 if green > 150 else 1)
PY
}

if ! stand_up; then
    if [ -x build/win/mcpstand.exe ]; then
        build/win/mcpstand.exe --lan --open --port "$PORT" >/dev/null 2>&1 &
        STAND=$!
        echo "phone-shot: started the stand on port $PORT for the shot" >&2
        sleep 15 # the app retries with a growing delay
    else
        echo "phone-shot: no stand and no server on port $PORT" >&2
    fi
fi

TMP=$(mktemp)
for try in 1 2 3 4 5 6 7 8; do
    "$ADB" exec-out screencap -p > "$TMP"
    if usable "$TMP"; then
        mv "$TMP" "$OUT"
        TMP=
        echo "phone-shot: wrote $OUT"
        exit 0
    fi
    sleep 3
done

echo "phone-shot: the app shows no link on the device; keeping $OUT" >&2
exit 0
