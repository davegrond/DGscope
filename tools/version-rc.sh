#!/bin/sh
# Generate the Windows VERSIONINFO resource from core/version.h.
set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
HEADER="$ROOT/core/version.h"

RELEASE=$(sed -n 's/^#define DGSCOPE_VERSION "\([0-9][0-9]*\.[0-9][0-9]*\)"/\1/p' "$HEADER" | tr -d '\r')
BUILD=$(sed -n 's/^#define DGSCOPE_BUILD \([0-9][0-9]*\)/\1/p' "$HEADER" | tr -d '\r')
APP=$(sed -n 's/^#define ZOYI_GUI_VERSION "\(.*\)"/\1/p' "$HEADER" | tr -d '\r')

[ -n "$RELEASE" ] || { echo "version-rc: DGSCOPE_VERSION is missing" >&2; exit 1; }
[ -n "$BUILD" ] || { echo "version-rc: DGSCOPE_BUILD is missing" >&2; exit 1; }
[ -n "$APP" ] || { echo "version-rc: ZOYI_GUI_VERSION is missing" >&2; exit 1; }

case "$APP" in
*".$BUILD") ;;
*) echo "version-rc: $APP does not end with .$BUILD" >&2; exit 1 ;;
esac

MAJOR=${RELEASE%%.*}
MINOR=${RELEASE#*.}

cat <<EOF
#include <windows.h>

// The window and taskbar icon. windres runs from the project root.
IDI_ICON1 ICON "packaging/DGscope.ico"

1 VERSIONINFO
FILEVERSION $MAJOR,$MINOR,0,$BUILD
PRODUCTVERSION $MAJOR,$MINOR,0,$BUILD
FILEFLAGSMASK 0x3fL
FILEFLAGS 0x0L
FILEOS 0x40004L
FILETYPE 0x1L
FILESUBTYPE 0x0L
BEGIN
    BLOCK "StringFileInfo"
    BEGIN
        BLOCK "040904b0"
        BEGIN
            VALUE "CompanyName", "DGscope contributors"
            VALUE "FileDescription", "DGscope oscilloscope, signal generator and multimeter"
            VALUE "FileVersion", "$MAJOR.$MINOR.0.$BUILD (build $BUILD)"
            VALUE "InternalName", "DGscope"
            VALUE "LegalCopyright", "MIT License"
            VALUE "OriginalFilename", "DGscope.exe"
            VALUE "ProductName", "DGscope"
            VALUE "ProductVersion", "$RELEASE"
        END
    END
    BLOCK "VarFileInfo"
    BEGIN
        VALUE "Translation", 0x409, 1200
    END
END
EOF
