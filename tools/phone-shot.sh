#!/usr/bin/env bash
# Capture the panel app into docs/beta/android-panel.png (portrait), the picture
# in the README and in the release body.
#
# The script starts the app on the emulator or phone, taps START so the traces
# move, and keeps the old picture when no device answers or the shot is wrong.
#
#   make phone-shot
#   ADB=/path/to/adb make phone-shot
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

PANEL=docs/beta/android-panel.png
SETTINGS=docs/beta/android-settings.png
# The shot is taken at the screen resolution of a modern phone; the file in
# docs/ is scaled down, because the README and the release show it small.
DOCS_WIDTH=${PHONE_DOCS_WIDTH:-1080}
# The shot itself is taken at the screen resolution of a modern phone.
SHOT_SIZE=${PHONE_SIZE:-1440x3120}
SHOT_DENSITY=${PHONE_DENSITY:-560}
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
SIZED=
REVERSED=
TMP=$(mktemp)
TMP2=$(mktemp)
TMPUI=$(mktemp)
cleanup() {
    rm -f "$TMP" "$TMP2" "$TMPUI"
    if [ -n "$SIZED" ]; then
        "$ADB" shell wm size reset >/dev/null 2>&1 || true
        "$ADB" shell wm density reset >/dev/null 2>&1 || true
    fi
    if [ -n "$REVERSED" ]; then
        "$ADB" reverse --remove "tcp:$PORT" >/dev/null 2>&1 || true
    fi
    if [ -n "$STAND" ]; then
        kill "$STAND" 2>/dev/null || true
        wait "$STAND" 2>/dev/null || true
    fi
}
trap cleanup EXIT

stand_up() {
    curl -sf -m 1 "http://127.0.0.1:$PORT/api/v1/info" >/dev/null 2>&1
}

# Scale the shot to the docs width; keep the original when scaling fails.
scale_shot() {
    src=$1
    dst=$2
    width=$(python - "$src" <<'PY'
import struct
import sys

try:
    data = open(sys.argv[1], "rb").read(24)
    print(struct.unpack(">I", data[16:20])[0])
except (OSError, struct.error):
    print(0)
PY
)
    if [ "${width:-0}" -le "$DOCS_WIDTH" ]; then
        cp "$src" "$dst"
        return 0
    fi
    if powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/scaleshot.ps1 \
        -In "$(cygpath -w "$src")" -Out "$(cygpath -w "$dst")" -Width "$DOCS_WIDTH"; then
        return 0
    fi
    cp "$src" "$dst"
}

# The panel is portrait; the shot must be a real PNG.
png_ok() {
    python - "$1" <<'PY'
import struct
import sys

path = sys.argv[1]
try:
    data = open(path, "rb").read()
except OSError:
    sys.exit(1)
if len(data) < 1024 or data[:8] != b"\x89PNG\r\n\x1a\n":
    sys.exit(1)
width, height = struct.unpack(">II", data[16:24])
sys.exit(0 if height > width else 1)
PY
}

# A UI dump gives the place of a key. The device path needs the exclusion,
# because this shell would turn /sdcard into a Windows path.
dump_ui() {
    MSYS2_ARG_CONV_EXCL='*' "$ADB" shell uiautomator dump /sdcard/dgscope.xml >/dev/null 2>&1 || return 1
    # Only the device path needs the exclusion: the local temp path must be
    # turned into a Windows path, or adb writes outside the temp folder.
    MSYS2_ARG_CONV_EXCL='/sdcard' "$ADB" pull /sdcard/dgscope.xml "$TMPUI" >/dev/null 2>&1 || return 1
}

# The centre of the first node with this text or description.
ui_center() {
    dump_ui || return 0
    python - "$TMPUI" "$1" <<'PY'
import re
import sys

text = open(sys.argv[1], encoding="utf-8").read()
label = re.escape(sys.argv[2])
match = re.search(
    r'(?:text|content-desc)="%s"[^>]*bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"' % label,
    text,
)
if match:
    print((int(match.group(1)) + int(match.group(3))) // 2,
          (int(match.group(2)) + int(match.group(4))) // 2)
PY
}

# The address box of the connect dialog.
ui_field_center() {
    dump_ui || return 0
    python - "$TMPUI" <<'PY'
import re
import sys

text = open(sys.argv[1], encoding="utf-8").read()
match = re.search(
    r'class="android.widget.EditText"[^>]*bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"',
    text,
)
if match:
    print((int(match.group(1)) + int(match.group(3))) // 2,
          (int(match.group(2)) + int(match.group(4))) // 2)
PY
}

# A fresh install has no address, so the app opens the connect dialog. Fill in
# the stand and press CONNECT; the app keeps the address and closes the dialog.
close_connect() {
    xy=$(ui_field_center)
    [ -n "$xy" ] || return 0
    "$ADB" shell input tap $xy
    sleep 1
    "$ADB" shell input text "127.0.0.1:$PORT"
    sleep 1
    # The dialog writes the label as "Connect", the settings key as "CONNECT".
    xy=$(ui_center Connect)
    [ -n "$xy" ] || return 0
    "$ADB" shell input tap $xy
    sleep 3
}

# VIRTUAL runs the meter that the app makes itself, so the shot shows a
# measurement without a PC or a stand.
tap_virtual() {
    xy=$(ui_center VIRTUAL)
    [ -n "$xy" ] || return 0
    "$ADB" shell input tap $xy
    sleep 3
}

# The apps show START while the meter is still. A UI dump gives its centre.
tap_start() {
    xy=$(ui_center START)
    if [ -n "$xy" ]; then
        "$ADB" shell input tap $xy
        sleep 2
    fi
}

# Only a shot of the panel with the virtual meter is useful: a dialog or an
# empty screen must not replace the picture in the README and the release.
panel_ok() {
    dump_ui || return 1
    python - "$TMPUI" <<'PY'
import sys

text = open(sys.argv[1], encoding="utf-8").read()
ok = "VIRTUAL" in text and "Connect to DGscope" not in text
sys.exit(0 if ok else 1)
PY
}

# The compact theme tab can compress below 100 kB. Check the actual tab
# labels and palette names rather than guessing from the PNG size.
settings_ok() {
    dump_ui || return 1
    python - "$TMPUI" <<'PY'
import sys

text = open(sys.argv[1], encoding="utf-8").read()
ok = all(label in text for label in ("SETTINGS", "THEMES", "DISPLAY", "SYSTEM", "Standard", "Ember", "Dark mode"))
import xml.etree.ElementTree as ET
root = ET.fromstring(text)
navy = any(node.get("text") == "Dark blue"
           for swatch in root.iter("node")
           if swatch.get("checked") == "true" or swatch.get("selected") == "true"
           for node in swatch.iter("node"))
ok = ok and navy and "Connect to DGscope" not in text
sys.exit(0 if ok else 1)
PY
}

# Open SETTINGS and write the screen at the same size as the panel shot.
capture_settings() {
    out=$1
    xy=$(ui_center SETTINGS)
    [ -n "$xy" ] || return 1
    "$ADB" shell input tap $xy
    sleep 2
    for try in 1 2 3; do
        "$ADB" exec-out screencap -p > "$TMP"
        if png_ok "$TMP" && settings_ok; then
            scale_shot "$TMP" "$TMP2"
            mv "$TMP2" "$out"
            TMP=$(mktemp)
            TMP2=$(mktemp)
            echo "phone-shot: wrote $out"
            return 0
        fi
        sleep 2
    done
    echo "phone-shot: no usable shot for $out; keeping the old one" >&2
    return 1
}

# Start one app, make the traces move and write the picture.
capture() {
    package=$1
    activity=$2
    out=$3
    "$ADB" shell am force-stop "$package" >/dev/null 2>&1 || true
    "$ADB" shell am start -n "$package/$activity" >/dev/null 2>&1 || true
    sleep 5
    close_connect
    tap_virtual
    tap_start
    sleep 3
    for try in 1 2 3 4 5; do
        "$ADB" exec-out screencap -p > "$TMP"
        if png_ok "$TMP" && [ "$(wc -c < "$TMP")" -gt 100000 ] && panel_ok; then
            scale_shot "$TMP" "$TMP2"
            mv "$TMP2" "$out"
            TMP=$(mktemp)
            TMP2=$(mktemp)
            echo "phone-shot: wrote $out"
            return 0
        fi
        sleep 3
    done
    echo "phone-shot: no usable shot for $out; keeping the old one" >&2
    return 1
}

# An emulator gets the screen size of a modern phone for the shot; a real
# phone keeps its own screen. The override is cleared again on exit.
size_shot() {
    if [ "$("$ADB" shell getprop ro.kernel.qemu 2>/dev/null | tr -d '\r')" = "1" ]; then
        "$ADB" shell wm size "$SHOT_SIZE" >/dev/null 2>&1 || return 0
        "$ADB" shell wm density "$SHOT_DENSITY" >/dev/null 2>&1 || true
        SIZED=1
    fi
}

# Emulator previews always use the local simulator. Never operate a real
# generator or overwrite the user's selected theme for a documentation shot.
tap_key() {
    local point
    point=$(ui_center "$1")
    [ -n "$point" ] || { echo "phone-shot: missing key $1" >&2; return 1; }
    "$ADB" shell input tap $point
    sleep 2
}

save_preview() {
    local target=$1
    "$ADB" exec-out screencap -p > "$TMP"
    png_ok "$TMP" && [ "$(wc -c < "$TMP")" -gt 100000 ] || { echo "phone-shot: invalid capture for $target" >&2; return 1; }
    scale_shot "$TMP" "$TMP2"
    mv "$TMP2" "$target"
    TMP2=$(mktemp)
    echo "phone-shot: wrote $target"
}

preview() {
    local package=nl.dgscope.remote.panel
    "$ADB" shell am force-stop "$package"
    "$ADB" shell am start -W -n "$package/.MainActivity" --es previewTheme "$1" >/dev/null
    for attempt in 1 2 3 4; do
        sleep 3
        if panel_ok && grep -q 'text="VIRTUAL"' "$TMPUI" && grep -q 'content-desc="GEN"' "$TMPUI"; then
            tap_start
            save_preview "$2"
            return 0
        fi
    done
    echo "phone-shot: simulator not ready for $1" >&2
    return 1
}

if [ "$("$ADB" shell getprop ro.kernel.qemu | tr -d '\r')" = 1 ]; then
    size_shot
    preview white docs/beta/android-theme-light.png
    preview darkmode docs/beta/android-theme-dark-mode.png
    # Keep the README, release and instrument captures in the same palette.
    preview navy "$PANEL"
    cp "$PANEL" docs/beta/android-theme-navy.png
    tap_key GEN
    tap_key SQUARE
    save_preview docs/beta/android-generator.png
    tap_key SCOPE
    tap_key DMM
    tap_key 'V AC'
    sleep 4
    tap_key HOLD
    save_preview docs/beta/android-dmm.png
    tap_key SCOPE
    capture_settings "$SETTINGS"
    exit 0
fi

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

# An app that points at 127.0.0.1 reaches the stand through the reverse tunnel.
if "$ADB" reverse "tcp:$PORT" "tcp:$PORT" >/dev/null 2>&1; then
    REVERSED=1
fi

size_shot
# A physical phone uses the owner's saved palette. Only replace the pair
# when the settings screen confirms Dark blue, without changing preferences.
candidate=$(mktemp)
if capture nl.dgscope.remote.panel .MainActivity "$candidate" && capture_settings "$SETTINGS"; then
    mv "$candidate" "$PANEL"
else
    rm -f "$candidate"
    echo "phone-shot: Dark blue not confirmed; keeping the existing pictures" >&2
fi
