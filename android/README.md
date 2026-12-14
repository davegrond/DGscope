# DGscope panel (Android)

One phone app for DGscope's remote API: the front of the meter in portrait. It
pairs with the desktop app, plots both channels and drives the main controls.
The served page at `/` in the app does the same in a browser; this app adds a
faster plot and it remembers the PC.

- **`panel`** (package `nl.dgscope.remote.panel`) - a screen on top, four
  knobs, fifteen keys, a marker row, a tools row and the Vpp, RMS and FREQ
  readouts of both channels.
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
- **Keys**: SETTINGS, CH1, CH2, AUTO, SINGLE, NORM, TRIG CH1, TRIG CH2,
  START/STOP, CENTER, SLOPE and the chalk key. Every label is in English.
- **Settings**: SETTINGS opens one screen with a block per subject: the colour
  theme, the brightness of the grid and of the X and Y axis, the link (the
  address, CONNECT and SCAN QR) and ABOUT (the installed version, CHECK and the
  release page). The screen scrolls, so a new block is all a later setting
  needs.
- **Themes**: The panel shares 17 themes with the desktop app. New installations
  use Standard. Existing theme choices keep their original index. A theme repaints the screen, the grid, both traces,
  the keys and the knobs, and the choice is kept in the app settings. GRID and
  X AND Y AXIS set how bright the grid lines and the centre axes are, from 50%
  to 250% in steps of ten; the default is 130%.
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
  measured period when the trace has no two crossings. With no period the pair
  still appears, so it can be placed by hand. A drag on or near a dashed line
  grabs that marker over the whole height of the plot and snaps it to the
  nearest sample with a short tick; the round A or B handle marks the spot. A
  drag anywhere else still moves the trace. The plot shows `ΔT`, `1/ΔT` and
  `ΔV` for CH1 and CH2. A and B stay where the finger puts them while the
  frames run; a new channel or time base places the pair again.
- **Spectrum**: the FFT key shows the spectrum of the chosen channel from the
  frame that is already on screen. It uses a Hann window and a zero-padded
  power-of-two block, with the peak in Hz and V. The view shows one decade
  around the strongest peak, so the fundamental and its first harmonics stay
  readable; the label gives the shown range. A tap switches between dBV and a
  linear scale. CH1/CH2 picks the source.
- **Math**: the MATH key draws CH1+CH2, CH1−CH2 or −CH1 with its own V/div that
  fits the trace. A tap walks through the three traces.
- **Persist**: PERSIST keeps the last eight sweeps of the chosen channel on the
  screen as fading lines, so a short event shows even when the newer frame has
  replaced it.
- **Average**: AVERAGE steps through 1, 4, 16 and 64. Above 1 the live trace is
  dimmed and an exponential average over that many sweeps is drawn in the colour
  of the channel, so noise calms down without a jump.
- **History**: HISTORY holds the last 80 frames. A drag on the screen walks
  back through them, and the plot shows the frame with its seq and its age. A
  tap or the LIVE key returns to the running trace.
- **Version**: SETTINGS asks GitHub for the newest release. When a newer version
  exists, one line in the strip says so and the key is lit. The card shows the
  installed and the new version, and INSTALL downloads the APK with a percent
  on the key and opens the system installer. Android asks once to allow
  installs from this app; the card says so. The file is checked against the
  SHA-256 of the release before the installer sees it. A release without an APK
  file still opens its page.
- **DMM**: the DMM key switches the meter to DMM and turns the scope screen
  into the digital display. The phone follows the meter's mode too and keeps
  the DMM screen up while the link restarts. It shows one large reading with
  its unit and function, a short trend, the health warning, the secondary
  frequency and the 13 function keys plus AUTO, HOLD, REL and SCOPE. Every key
  writes to the meter; the reading shown is the one the meter confirms.
- **Generator**: when the meter is in GEN mode the phone shows the shape, the
  frequency, the duty of a square wave and the output state, with a preview.
  GOLF walks the shapes, − and + step the frequency on a 1-2-5 ladder, and the
  output key switches the output. Every value shown is the one the meter
  confirms.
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
`sub`, `frame`, `state`, `instrument`, `meas` and `cmd`/`ack`. The
`instrument` message carries the meter mode and the DMM or generator values
that belong to it; `mode.set`, `dmm.set` and `generator.set` are the matching
writes. `dmm.set` takes a function index, AUTO, HOLD or REL.
Pairing is a `POST` to `/api/v1/pair`. The desktop side lives in
`core/remoteserver.cpp`, `core/remoteapi.cpp` and `core/remotehub.cpp`.

## Build

Open the `android` folder in Android Studio (2025.3 or later). Or, with the
Android SDK and a JDK 17 in place:

    cd android
    echo 'sdk.dir=C:/Android/Sdk' > local.properties
    ./gradlew assembleDebug

The debug APK lands in `panel/build/outputs/apk/debug/panel-debug.apk`. The
package is `nl.dgscope.remote.panel`; this is the only phone app from 1.40.
The version comes from `core/version.h`, so a debug build reports the same
version as the release in the tree.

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

1.51 added hand-dragged markers, the FFT and math views, and the DMM and
generator screens. 1.52 makes the marker line itself the drag handle, keeps
the FFT on a readable range around the peak, and adds the DMM key that switches
the meter and the phone together. The DMM screen stays up while the link
restarts after the mode change. 1.53 gives RMS in place of V/div in the corner
readout and keeps Vpp, frequency and RMS of CH1 in the left corner. 1.54 adds
the tools row: persist, average, history and the version check. 1.55 turns
every label into English, makes MENU into SETTINGS and adds five colour
themes, with the look of 1.54 as the default. 1.56 adds the brightness of the
grid and of the X and Y axis to SETTINGS.

Not checked yet: a real phone and a real meter.
