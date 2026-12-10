# DGscope project instructions

## Publishing

When the user says **publiceer**, **publish**, **release**, or asks to ship the
current work, complete the whole release. Do not stop after committing and
pushing the source.

Work in the real checkout, not a temporary chat workspace. On this machine that
is `E:\NAS\Retrocomp\zoyi_gui`, on branch `smooth-nl`, with `fork` pointing at
`davegrond/DGscope`.

1. Make sure the working tree is clean and `HEAD` matches `fork/smooth-nl`.
2. Write the highlights for the next release in `release/<version>.md`, using the
   actual changes. Commit and push that note first: `tools/release.sh` refuses
   to run with a dirty tree.
3. From the UCRT64 shell, run:

       make publish VERSION=<version>

   This preflights the current tree, bumps `core/version.h`, points the README
   download links at the new release, regenerates the screenshots, prepends
   `CHANGELOG.md`, builds, runs the regression tests, commits, tags
   `release-<version>`, pushes the branch and tag, and returns. The tag workflow
   publishes in the background. `make release` only prepares and pushes; use
   `make publish` for a publish request.
4. The release gate is the workflow, not a local wait. It creates a private
   draft, checks the target commit and the attached EXE (state, size and
   SHA-256 against the release notes), and only then makes the release public.
   Do not poll GitHub: `make publish` deliberately does not wait. If the
   workflow fails, diagnose it from the run log.
5. A fresh-download check is optional and must never hold up a release. Run it
   only when the user asks for it or when the upload is in doubt:

       make verify-release VERSION=<version>

   It waits at most two minutes and verifies the published target, asset,
   build and SHA-256 by downloading the EXE. Set `GH_TOKEN` to avoid GitHub's
   anonymous rate limit. If it cannot check (rate limit, network), report that
   instead of waiting longer or retrying in a loop.

6. Confirm that `HEAD`, `fork/smooth-nl`, and `release-<version>` all point at the
   same commit and that the working tree is clean.
7. Report the release URL, the EXE URL, the version, the SHA-256, and any checks
   that could not be run.

A publish request authorizes the next version bump, the release tag, and the push
needed to publish the EXE. Do not bump the version for ordinary changes. If the
tag workflow fails, diagnose and fix it; do not describe the work as published
until the release and its asset are verified. Interface text stays Dutch; code,
comments, and commit messages stay English. Code signing is not part of this
project.

## Phone app (Android)

This section is the handover for the follow-up thread **dgscope followup**.

- **Source**: three Gradle modules under `android/`. `app` is the wide
  landscape app, `panel` the portrait front panel (`nl.dgscope.remote.panel`),
  and `shared` the protocol, socket, connect dialog, scanner, keys, CRT effect
  and chalk layer. Interface text is Dutch; code and comments are English.
  Build with `cd android && ./gradlew assembleDebug` (JDK 17, `JAVA_HOME` to
  the Android Studio JBR, SDK in `C:/Android/Sdk`). The APKs land in
  `app/build/outputs/apk/debug/app-debug.apk` and
  `panel/build/outputs/apk/debug/panel-debug.apk`.
- **Tube and chalk** (`shared/.../CrtEffect.kt`, `NotesOverlay.kt`):
  `CrtScreen` scales the whole picture from a dot to a line to the open image
  (720 ms) and back on close (560 ms). Keep the timing near that; a long effect
  feels broken. The chalk key sends `stop` before it opens, so the trace under
  the strokes does not move; the eraser cuts points out of the strokes and
  keeps the rest. Both apps use the same two files.
- **Tap zones** (`ScopeScreen.kt`): `ZONE = 0.30` of each side, measured as a
  share of that side, so a tap counts for the edge it is nearest to. Left is one
  time/div step slower, right one step faster, top and bottom change the V/div
  of the chosen channel, the middle opens the full measurement box for six
  seconds. A tap in the left third used to count as a middle tap and opened the
  box; keep the bands proportional, not a fixed pixel width.
- **Time base while stopped**: `FramePump::stepTimeScale` returns when the meter
  is not running, so the time/div only changes during RUN. The app shows
  "Druk op START om de tijd/div te wijzigen." in that case. Do not remove that
  guard without testing the held record and the window logic.
- **Measurement strip**: shows every value all the time; the full box is only an
  overlay on a middle tap.
- **Launcher icon**: adaptive icon in `mipmap-anydpi-v26` with a colour
  background and a foreground PNG per density. The foreground is made from
  `packaging/DGscope.png`: crop the frame, scale the screen to 264 of 432 (the
  66/108 safe zone) and centre it. Check with
  `aapt2 dump badging` (`application-icon-*` must point at the adaptive XML) and
  by opening App info on the emulator. The Play Protect dialog can show the icon
  of the app that is already installed; a clean install shows the new one.
- **Emulator test**: `emulator -avd dgscope -no-window -no-audio -no-boot-anim
  -no-snapshot -gpu swiftshader_indirect`, then
  `build/win/mcpstand.exe --port 8733 --open`, `adb reverse tcp:8733 tcp:8733`,
  and write `shared_prefs/dgscope.xml` with `host=127.0.0.1:8733` through
  `run-as nl.dgscope.remote`. Drive the app with `adb shell input tap` and
  `exec-out screencap`. The MCP endpoint on the same port (`set_channel`,
  `set_timebase`) prepares a screenshot with both traces.
- **Release screenshots**: `docs/beta/android.png` (2400x1080, the wide app)
  and `docs/beta/android-panel.png` (1080x2400, the panel app) from the
  emulator, both with live traces. `make phone-shot` starts both apps itself and
  writes the two files.

## Release trap

`tools/release.sh` stops with "tag release-<version> already exists" when a
stale local tag is left from an earlier attempt. The prepared commit is kept:
delete the tag (`git tag -d release-<version>`), tag that commit
(`git tag -a release-<version> -m "DGscope <version>" HEAD`) and push the branch
and the tag. `.local/` is ignored; the script runs `git add -A`.
