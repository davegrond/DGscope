#!/usr/bin/env bash
# Capture both phone apps into docs/beta/android.png (wide, landscape) and
# docs/beta/android-panel.png (panel, portrait), the pictures in the README and
# in the release body.
#
# The script starts each app on the emulator or phone, taps START so the traces
# move, and keeps the old picture when no device answers or the shot is wrong.
#
#   make phone-shot
#   ADB=/path/to/adb make phone-shot
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

WIDE=docs/beta/android.png
PANEL=docs/beta/android-panel.png
PORT=${PHONE_PORT:-8731}
ADB=${ADB:-${ANDROID_HOME:-C:/Android/Sdk}/platform-tools/adb.exe}
if [ ! -x "$ADB" ]; then
    ADB=$(command -v adb || true)
fi
if [ -z "$ADB" ] || ! "$ADB" get-state >/dev/null 2>&1; then
    echo "phone-shot: no emulator or phone attached; keeping the pictures" >&2
    exit 0
fi

STAND=
TMP=$(mktemp)
TMPUI=$(mktemp)
cleanup() {
    rm -f "$TMP" "$TMPUI"
    if [ -n "$STAND" ]; then
        kill "$STAND" 2>/dev/null || true
        wait "$STAND" 2>/dev/null || true
    fi
}
trap cleanup EXIT

stand_up() {
    curl -sf -m 1 "http://127.0.0.1:$PORT/api/v1/info" >/dev/null 2>&1
}

# Landscape for the wide app, portrait for the panel; both must be real PNGs.
png_ok() {
    python - "$1" "$2" <<'PY'
import struct
import sys

path, mode = sys.argv[1], sys.argv[2]
try:
    data = open(path, "rb").read()
except OSError:
    sys.exit(1)
if len(data) < 1024 or data[:8] != b"\x89PNG\r\n\x1a\n":
    sys.exit(1)
width, height = struct.unpack(">II", data[16:24])
sys.exit(0 if (width > height) == (mode == "wide") else 1)
PY
}

# The apps show START while the meter is still. A UI dump gives its centre.
tap_start() {
    "$ADB" shell uiautomator dump /sdcard/dgscope.xml >/dev/null 2>&1 || return 0
    "$ADB" pull /sdcard/dgscope.xml "$TMPUI" >/dev/null 2>&1 || return 0
    xy=$(python - "$TMPUI" <<'PY'
import re
import sys

text = open(sys.argv[1], encoding="utf-8").read()
for match in re.finditer(r'text="START"[^>]*bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"', text):
    x = (int(match.group(1)) + int(match.group(3))) // 2
    y = (int(match.group(2)) + int(match.group(4))) // 2
    print(x, y)
    break
PY
)
    if [ -n "$xy" ]; then
        "$ADB" shell input tap $xy
        sleep 2
    fi
}

# Start one app, make the traces move and write the picture.
capture() {
    package=$1
    activity=$2
    out=$3
    mode=$4
    "$ADB" shell am force-stop "$package" >/dev/null 2>&1 || true
    "$ADB" shell am start -n "$package/$activity" >/dev/null 2>&1 || true
    sleep 5
    tap_start
    sleep 3
    for try in 1 2 3 4 5; do
        "$ADB" exec-out screencap -p > "$TMP"
        if png_ok "$TMP" "$mode" && [ "$(wc -c < "$TMP")" -gt 100000 ]; then
            mv "$TMP" "$out"
            TMP=$(mktemp)
            echo "phone-shot: wrote $out"
            return 0
        fi
        sleep 3
    done
    echo "phone-shot: no usable $mode shot for $out; keeping the old one" >&2
    return 1
}

if ! stand_up; then
    if [ -x build/win/mcpstand.exe ]; then
        build/win/mcpstand.exe --lan --port "$PORT" >/dev/null 2>&1 &
        STAND=$!
        echo "phone-shot: started the stand on port $PORT for the shots" >&2
        sleep 15 # the app retries with a growing delay
    else
        echo "phone-shot: no stand and no server on port $PORT" >&2
    fi
fi

capture nl.dgscope.remote .MainActivity "$WIDE" wide || true
capture nl.dgscope.remote.panel .MainActivity "$PANEL" panel || true
