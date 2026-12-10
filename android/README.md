# DGscope remote (Android)

Two phone apps for DGscope's remote API. Both pair with the desktop app, plot
both channels and drive the main controls. The served page at `/` in the app
does the same in a browser; these apps add a faster plot and they remember the
PC and the token.

- **`app`** — the wide app in landscape, built around the plot and one column
  of controls.
- **`panel`** — the front of the meter in portrait: a screen on top, four
  knobs, twelve keys and the Vpp, RMS and FREQ readouts.
- **`shared`** — the protocol, the socket, the connect dialog, the scanner, the
  keys, the tube effect and the chalk layer. Both apps use it.

## What it does

Both apps hide the system bars and keep the screen on. The wide app is one
landscape screen, like the meter face: no tabs.

- **Kopregel** — connection state, sample rate, points, time per division,
  trigger sweep and source, RUNNING or STOPPED, then STOP/RUN, SINGLE, AUTO,
  MID and Verbinden.
- **Spoor** — black screen with a 10 by 8 grid and brighter centre lines. One
  line through the middle of every column, with a segment for the min/max
  spread of that column. CH1 yellow, CH2 teal, trigger arrows on both edges.
- **Meetstrook** — one thin line per channel along the bottom of the plot:
  Vmin, Vmax, Vpp, Freq, Tijd and Duty. The wave in the middle stays free. A
  tap in the middle of the plot opens the full box for six seconds.
- **Tikzones** — a tap near an edge of the plot steps a value. Each band is a
  third of that side, so it is easy to hit. Left: time/div one step slower, so
  the wave widens. Right: one step faster, so more cycles fit. Top and bottom:
  V/div of the chosen channel, larger or smaller. The chosen channel colours
  the edge of the plot. A swipe changes nothing. The meter takes a new time/div
  only while it runs; when it is stopped, the app says so.
- **Bediening** — in the right-hand column: time/div; channel choice with V/div
  and position; trigger source, sweep (AUTO, NORM, ENKEL), level and slope.
  Press and hold a step button to repeat. The column fits without scrolling.
- **Verbinden** — the address of the PC. A code is only needed when the PC asks
  for one: with **Koppelcode vereisen** off in Systeem → Server, the phone gets
  the token on its own network without a code. The address and the token are
  kept, and a lost socket comes back with a growing wait.

**Tekenen** — the chalk key (✎) sends `stop`, then opens a white chalk layer
over the plot. Drag to draw, pick the eraser (⌫) to cut strokes away, × clears
the layer and **KLAAR** closes it. The meter stays stopped after a note; press
START to run again.

**Paneel** — the second app uses the same functions in another shape. Drag a
knob up or down to step its value: V/DIV, POSITIE, TIJD and TRIGGER. The keys
cover the menu, channel choice, AUTO, ENKEL, NORM, the trigger source and
slope, MID, START/STOP and the chalk. It listens on the same prefs and the same
protocol.

**Buis** — both apps play a short CRT effect on launch and on close: a dot, a
line, then the picture; on the way out the picture falls back to a line and a
dot. The whole screen is scaled, so the line is the picture itself. It lasts
about 0.7 s on and 0.55 s off, once.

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

The debug APKs land in `app/build/outputs/apk/debug/app-debug.apk` and
`panel/build/outputs/apk/debug/panel-debug.apk`. The package of the panel app
is `nl.dgscope.remote.panel`, so both install side by side.

## Release

A `release-<version>` tag builds both signed APKs and attaches them to the same
GitHub release as the Windows executable:

- `DGscope-<version>-android.apk` — the wide app;
- `DGscope-<version>-android-panel.apk` — the panel app.

A signed build by hand:

    cd android
    ./gradlew assembleRelease -PdgscopeVersion=1.15 -PdgscopeBuild=177

That signs both `app-release.apk` and `panel-release.apk`.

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

The five phases of the plan are in: the black scope face, the controls on
screen, no pairing code on an own network, a whole trace at 60 frames, and a
reconnect with backoff. It builds (`gradle assembleDebug`) and it ran on the
Android 36 emulator against `make mcp-stand --lan --open`: connect with the
address only, live traces on both channels, the full measurement box, run and
stop, V/div, offset, time base, trigger source, sweep and level, and the state
events that keep the header in step.

The thin measurement strip, the column without scrolling and the four tap
zones came in after that: on the emulator every zone steps one value per tap,
the strip leaves the middle of the plot free, the box opens on a middle tap and
closes by itself, and a slow swipe changes nothing. The bands were widened to a
third of each side after a phone test: a tap in the left third used to count as
a middle tap and opened the box. Left and right now step the time/div in both
directions.

Not checked yet: a real phone, a real meter, and more than one client at once.
The horizontal position has no op in the protocol, so the app has no knob for
it; the meter keeps its own position across a time base change.

Next steps: a meter page (read-only DMM), and a load pass with two phones plus
the desktop view.
