#!/bin/sh
# Verify that core/version.h is internally consistent and that it can generate
# the Windows VERSIONINFO resource. Usage: tools/check-version.sh [--version X.Y]
set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
HEADER="$ROOT/core/version.h"

RELEASE=$(sed -n 's/^#define DGSCOPE_VERSION "\([0-9][0-9]*\.[0-9][0-9]*\)"/\1/p' "$HEADER" | tr -d '\r')
BUILD=$(sed -n 's/^#define DGSCOPE_BUILD \([0-9][0-9]*\)/\1/p' "$HEADER" | tr -d '\r')
APP=$(sed -n 's/^#define ZOYI_GUI_VERSION "\(.*\)"/\1/p' "$HEADER" | tr -d '\r')

fail() {
    echo "check-version: $*" >&2
    exit 1
}

[ -n "$RELEASE" ] || fail "DGSCOPE_VERSION is missing"
[ -n "$BUILD" ] || fail "DGSCOPE_BUILD is missing"
[ -n "$APP" ] || fail "ZOYI_GUI_VERSION is missing"

EXPECTED=
if [ "$#" -gt 0 ]; then
    [ "$1" = "--version" ] && [ "$#" -eq 2 ] || {
        echo "usage: tools/check-version.sh [--version X.Y]" >&2
        exit 2
    }
    EXPECTED=$2
fi

case "$APP" in
*".$BUILD") ;;
*) fail "$APP does not end with .$BUILD" ;;
esac

case "$APP" in
"$RELEASE".*) ;;
*) fail "ZOYI_GUI_VERSION ($APP) does not follow the $RELEASE line" ;;
esac

if [ -n "$EXPECTED" ] && [ "$RELEASE" != "$EXPECTED" ]; then
    fail "DGSCOPE_VERSION is $RELEASE, expected $EXPECTED"
fi

MAJOR=${RELEASE%%.*}
MINOR=${RELEASE#*.}

TMP=$(mktemp)
trap 'rm -f "$TMP"' EXIT HUP INT TERM
sh "$ROOT/tools/version-rc.sh" > "$TMP" || fail "cannot generate the VERSIONINFO resource"
grep -Fq "FILEVERSION $MAJOR,$MINOR,0,$BUILD" "$TMP" || fail "VERSIONINFO has the wrong FILEVERSION"
grep -Fq "VALUE \"ProductVersion\", \"$RELEASE\"" "$TMP" || fail "VERSIONINFO has the wrong ProductVersion"

echo "version ok: $RELEASE (build $BUILD), app $APP"
