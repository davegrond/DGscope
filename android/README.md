# DGscope panel (Android)

One phone app for DGscope's remote API: the front of the meter in portrait. It
pairs with the desktop app, plots both channels and drives the main controls.
The served page at `/` in the app does the same in a browser; this app adds a
faster plot and it remembers the PC.

- **`panel`** (package `nl.dgscope.remote.panel`) - a screen on top, four
  knobs, fifteen keys and a marker row and the Vpp, RMS and FREQ readouts of both
  channels.
- **`shared`** - the protocol, the socket, the connect dialog, the scanner, the
  keys, the tube effect and the chalk layer.

## What it does

The app hides the system bars and keeps the screen on.

- **Slice**: both traces on a 10 by 8 grid with square cells, a trigger arrow
  on each edge, the Vpp and frequency of the chosen channel in the corner and
  the V/div and time/div along the bottom.
- **Knobs**: V/DIV, POSITIE, TIJD and TRIGGER step on a tap or a short drag;
  the left half of a knob steps back, the right half steps forward, and the
  whole label area answers. The pointer carries the colour of the line it
  changes: pink for V/div, yellow for CH1, blue for CH2, white for time and
  orange for the trigger. The knobs work on the chosen channel. A tap on the
  left or right half of the screen steps the time base; a tap above or below
  the middle steps the V/div of the chosen channel. A hold and a drag on the
  screen move the chosen trace up or down: the trace follows the finger, and
  the position is sent when the finger lifts. A hold blocks the tap, so the
  two never fight.
- **Keys**: MENU, CH1, CH2, AUTO, ENKEL, NORM, TRIG CH1, TRIG CH2,
  START/STOP, MID, HELLING and the chalk key.
- **Readouts**: Vpp, RMS and FREQ for CH1 and CH2, one line each. The tag of
  the chosen channel is bright and the other tag is grey, so it is never a
  guess which channel the knobs work on.
- **Rate line**: the strip under the screen shows `BRON`, the new frames per
  second that the meter makes, and `ONTVANGEN`, the frames per second that
  reach the app. A lower received rate means the link dropped frames.
- **Background**: when the app is not visible, it closes the stream and clears
  the rate line. It opens the link again when it comes back, so a phone that
  lies down does not keep the meter busy.
- **Markers**: MARKER switches two time markers on or off and PLAATS places
  them again. Auto place puts A and B one period apart on the chosen channel:
  the first two crossings of the trigger level in the trigger direction, or the
  measured period when the trace has no two crossings. The plot shows the lines
  with A and B, a shaded band and the time between them; the marker row shows
  the time, the frequency that belongs to it and the change on both channels.
  A new channel or time base places them again.
- **Chalk**: the chalk key (✎) sends `stop`, then opens a white layer over the
  plot. Drag to draw, pick the eraser to cut strokes away, × clears the layer
  and KLAAR closes it. The meter stays stopped after a note; press START to run
  again.
- **Tube**: a short CRT effect on launch and on close: a dot, a line, then the
  picture; on the way out the picture falls back to a line and a dot. About
  0.7 s on and 0.55 s off, once.
- **Connect**: the address of the PC, or scan the code. The address is kept,
  and a lost socket comes back with a growing wait.

Protocol: WebSocket at `/api/v1/ws` with `hello` → `welcome`, then
`sub`, `frame`, `state`, `meas` and `cmd`/`ack`. Pairing is a `POST` to
`/api/v1/pair`. The desktop side lives in `core/remoteserver.cpp`,
`core/remoteapi.cpp` and `core/remotehub.cpp`.

## Build

Open the `android` folder in Android Studio (2025.3 or later). Or, with the
Android SDK and a JDK 17 in place:

    cd android
    echo 'sdk.dir=C:/Android/Sdk' > local.properties
    ./gradlew assembleDebug

The debug APK lands in `panel/build/outputs/apk/debug/panel-debug.apk`. The
package is `nl.dgscope.remote.panel`; this is the only phone app from 1.40.

## Release

A `release-<version>` tag builds the signed APK and attaches it to the same
GitHub release as the Windows executable:
`DGscope-<version>-android-panel.apk`.

A signed build by hand:

    cd android
    ./gradlew assembleRelease -PdgscopeVersion=1.40 -PdgscopeBuild=202

That signs `panel-release.apk`.

The key and its passwords come from `release/keystore.properties`, or from the
variables `ANDROID_KEYSTORE_FILE`, `ANDROID_KEYSTORE_PASSWORD`,
`ANDROID_KEY_ALIAS` and `ANDROID_KEY_PASSWORD`. The `release/` folder stays out
of git; keep a backup of it.

The workflow reads the same values from the repo secrets with those names, plus
`ANDROID_KEYSTORE_BASE64` for the key file itself. See
`release/LEESMIJ.txt` on this machine for the current values.

The build uses AGP 9.2.0, Kotlin 2.2.10, Compose BOM 2026.02.01 and OkHttp.
`compileSdk` is 36, `minSdk` is 26. The app allows plain HTTP because the
desktop app has no TLS in v1; use it on your own network only.

## Status

The app builds and it ran on the Android 36 emulator against
`build/win/mcpstand.exe --lan`: live traces on both channels, both readout
lines, the markers with auto place on CH1 and CH2, run and stop, V/div,
offset, time base, trigger source, sweep and level, the chalk layer and the
connect dialog.

Not checked yet: a real phone and a real meter.
