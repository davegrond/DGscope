# DGscope remote (Android)

The phone app for DGscope's remote API. It pairs with the desktop app, plots
both channels and drives the main controls. The served page at `/` in the app
does the same in a browser; this app adds a faster plot and it remembers the
PC and the token.

## What it does

- **Verbinden** — address of the PC and the six-digit code from
  Systeem → Server. The token and the address are kept, so the next start
  connects at once.
- **Scope** — both traces from the min/max frame, 10 by 8 divisions, with the
  firmware readouts (Vpp, Vrms, frequency, period) under the plot.
- **Besturing** — run, stop, single, autoscale and centre; V/div and offset per
  channel; time base; trigger level, slope and source. Steppers only, like the
  plan asks.

Protocol: WebSocket at `/api/v1/ws` with `hello` → `welcome`, then
`sub`, `frame`, `state`, `meas` and `cmd`/`ack`. Pairing is a `POST` to
`/api/v1/pair`. The desktop side lives in `core/remoteserver.cpp`,
`core/remoteapi.cpp` and `core/remotehub.cpp`.

## Build

Open the `android` folder in Android Studio (2025.3 or later). Or, with the
Android SDK and a JDK 17 in place:

    cd android
    echo 'sdk.dir=C:/Android/Sdk' > local.properties
    gradle assembleDebug

The debug APK lands in `app/build/outputs/apk/debug/app-debug.apk`.

## Release

A `release-<version>` tag builds the signed APK and attaches it to the same
GitHub release as the Windows executable, as `DGscope-<version>-android.apk`.

A signed build by hand:

    cd android
    ./gradlew assembleRelease -PdgscopeVersion=1.15 -PdgscopeBuild=177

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

First version of the native app, written against the protocol the served page
already uses. It builds (`gradle assembleDebug`) and it ran on the Android 36
emulator against `make mcp-stand`: pairing with the code, the token saved, a
reconnect at the next start, live traces on both channels, the CH1 readouts,
run and stop, V/div, offset, time base and trigger buttons, and the state
events that keep the header in step.
Not checked yet: a real phone, a real meter, more than one client, and the
meter page. It also shows the last measurements when the meter reports none;
a stale chip is still open.

Next steps from the plan: a meter page (read-only DMM), a reconnect with
backoff, and a load pass with two phones plus the desktop view.
