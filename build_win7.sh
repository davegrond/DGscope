#!/bin/bash
# Legacy Windows 7 build: the official shared Qt 5.15.2 (MinGW 8.1, 64-bit),
# which still supports Windows 7; Qt 6 needs Windows 10. DGscope no longer
# builds or ships this package; the script is kept for local use only:
#   QT_DIR=<Qt>/5.15.2/mingw81_64 PATH=<Qt>/Tools/mingw810_64/bin:$PATH ./build_win7.sh
# The result is build/win7/DGscope-win7/ (DGscope.exe plus the Qt and
# MinGW DLLs); the whole folder is needed to run it.
set -euo pipefail
cd "$(dirname "$0")"
: "${QT_DIR:?set QT_DIR to the Qt 5.15 mingw81_64 folder}"
# A D:\... path breaks PATH (the colon) in Git Bash.
command -v cygpath >/dev/null && QT_DIR=$(cygpath -u "$QT_DIR")

# For a toolchain without zlib, point ZLIB_DIR to a locally built zlib (headers and libz.a).
ZLIB_INCLUDE=()
ZLIB_LIB=(-lz)
if [[ -n ${ZLIB_DIR:-} ]]; then
    ZLIB_INCLUDE+=("-I$ZLIB_DIR")
    ZLIB_LIB=("$ZLIB_DIR/libz.a")
fi

BUILD=build/win7
OUT=$BUILD/DGscope-win7
INC="-isystem $QT_DIR/include"
for m in QtCore QtGui QtWidgets QtSerialPort QtNetwork; do INC="$INC -isystem $QT_DIR/include/$m"; done
CXXFLAGS="-std=c++17 -O2 -g -Wall -Wextra -DQT_NO_DEBUG -DZOYI_SHARED_QT -DUNICODE -D_UNICODE \
  -DQT_CORE_LIB -DQT_GUI_LIB -DQT_WIDGETS_LIB -DQT_SERIALPORT_LIB $INC -I."
MOC_HEADERS="core/scpiclient.h core/framepump.h ui/mainwindow.h ui/waveview.h ui/pcdecoderpanel.h \
  ui/overview.h ui/controldock.h ui/measbar.h ui/dmmpanel.h ui/genpanel.h ui/analysispanel.h"

mkdir -p "$BUILD/moc" "$OUT"
objs=()
for h in $MOC_HEADERS; do
    m="$BUILD/moc/moc_$(echo "$h" | tr / _ | sed 's/\.h$//').cpp"
    "$QT_DIR/bin/moc" -I. "$h" -o "$m"
    o="${m%.cpp}.o"
    g++ $CXXFLAGS -c "$m" -o "$o"
    objs+=("$o")
done
resource="$BUILD/qrc_displays.cpp"
"$QT_DIR/bin/rcc" -name zoyi_displays ui/displays.qrc -o "$resource"
for s in main.cpp core/*.cpp ui/*.cpp "$resource"; do
    o="$BUILD/$(echo "$s" | tr / _ | sed 's/\.cpp$//').o"
    g++ $CXXFLAGS "${ZLIB_INCLUDE[@]}" -c "$s" -o "$o"
    objs+=("$o")
done
g++ -mwindows -o "$OUT/DGscope.exe" "${objs[@]}" -L"$QT_DIR/lib" \
    -lQt5SerialPort -lQt5Network -lQt5Widgets -lQt5Gui -lQt5Core -ldbghelp -lwinmm "${ZLIB_LIB[@]}"
# The files it needs, copied by hand (windeployqt 5.15 did not find the platform plugin here).
for d in Qt5Core Qt5Gui Qt5Widgets Qt5SerialPort Qt5Network; do cp "$QT_DIR/bin/$d.dll" "$OUT/"; done
mkdir -p "$OUT/platforms" "$OUT/styles" "$OUT/imageformats"
cp "$QT_DIR/plugins/platforms/qwindows.dll" "$OUT/platforms/"
cp "$QT_DIR/plugins/styles/qwindowsvistastyle.dll" "$OUT/styles/"
cp "$QT_DIR/plugins/imageformats/qjpeg.dll" "$OUT/imageformats/"
gxx=$(dirname "$(command -v g++)")
for d in libgcc_s_seh-1 libstdc++-6 libwinpthread-1; do cp "$gxx/$d.dll" "$OUT/"; done
