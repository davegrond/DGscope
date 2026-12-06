#!/bin/sh
# Verify that core/version.h is internally consistent and that it can generate
# the Windows VERSIONINFO resource. Usage: tools/check-version.sh [--beta X.Y]
set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
HEADER="$ROOT/core/version.h"

BETA=$(sed -n 's/^#define DGSCOPE_BETA "\([0-9][0-9]*\.[0-9][0-9]*\)"/\1/p' "$HEADER" | tr -d '\r')
BUILD=$(sed -n 's/^#define DGSCOPE_BUILD \([0-9][0-9]*\)/\1/p' "$HEADER" | tr -d '\r')
VERSION=$(sed -n 's/^#define ZOYI_GUI_VERSION "\(.*\)"/\1/p' "$HEADER" | tr -d '\r')

fail() {
    echo "check-version: $*" >&2
    exit 1
}

[ -n "$BETA" ] || fail "DGSCOPE_BETA is missing"
[ -n "$BUILD" ] || fail "DGSCOPE_BUILD is missing"
[ -n "$VERSION" ] || fail "ZOYI_GUI_VERSION is missing"

EXPECTED=
if [ "$#" -gt 0 ]; then
    [ "$1" = "--beta" ] && [ "$#" -eq 2 ] || {
        echo "usage: tools/check-version.sh [--beta X.Y]" >&2
        exit 2
    }
    EXPECTED=$2
fi

case "$VERSION" in
*".$BUILD") ;;
*) fail "$VERSION does not end with .$BUILD" ;;
esac

if [ -n "$EXPECTED" ] && [ "$BETA" != "$EXPECTED" ]; then
    fail "DGSCOPE_BETA is $BETA, expected $EXPECTED"
fi

MAJOR=${BETA%%.*}
MINOR=${BETA#*.}

TMP=$(mktemp)
trap 'rm -f "$TMP"' EXIT HUP INT TERM
sh "$ROOT/tools/version-rc.sh" > "$TMP" || fail "cannot generate the VERSIONINFO resource"
grep -Fq "FILEVERSION $MAJOR,$MINOR,0,$BUILD" "$TMP" || fail "VERSIONINFO has the wrong FILEVERSION"
grep -Fq "VALUE \"ProductVersion\", \"Beta $BETA\"" "$TMP" || fail "VERSIONINFO has the wrong ProductVersion"

echo "version ok: Beta $BETA (build $BUILD), app $VERSION"
