# DGscope project instructions

## Publishing

When the user says **publiceer**, **publish**, **release**, or asks to ship the
current work, do the whole round in one go: commit the work, publish it, and
sync the local checkout. Do not stop after committing and pushing the source.

Work in the real checkout, not a temporary chat workspace. On this machine that
is `E:\NAS\Retrocomp\zoyi_gui`, on branch `smooth-nl`, with `fork` pointing at
`davegrond/DGscope`.

1. Commit the pending work: stage the files of this change, write an English
   message that says what changed and why, and push it so that `HEAD` matches
   `fork/smooth-nl`. For a publication only, add the commit trailer
   `DGscope-CI: release-prep` on its own line to this source commit. This
   defers platform builds to the mandatory tag workflow. Never use the
   trailer on ordinary pushes. A publish request includes this commit. Do not
   ask for a separate yes. Leave files you did not touch alone.
2. Write the highlights for the next release in `release/<version>.md`, using the
   actual changes. Commit and push that note first: `tools/release.sh` refuses
   to run with a dirty tree.
3. From the UCRT64 shell, run:

       make publish VERSION=<version>

   This preflights the version and README links, bumps `core/version.h`, points the README
   download links at the new release, regenerates the screenshots, prepends
   `CHANGELOG.md`, builds, runs the regression tests, commits, tags
   `release-<version>`, pushes the branch and tag, waits for the tag workflow to
   publish, and copies the published EXE and the panel APK into `build/local/` with
   their release names. `make release` only prepares and pushes; use
   `make publish` for a publish request.
4. The release gate is the workflow, not a local wait. It creates a private
   draft, checks the target commit and the attached EXE (state, size and
   SHA-256 against the release notes), and only then makes the release public.
   Do not poll GitHub with a separate loop: `make publish` waits for the
   workflow itself, up to 15 minutes. If it stops because the workflow is late
   or failed, run `make sync-local VERSION=<version>` once the release is up,
   and diagnose from the run log.
5. A fresh-download check is optional and must never hold up a release. Run it
   only when the user asks for it or when the upload is in doubt:

       make verify-release VERSION=<version>

   It waits at most two minutes and verifies the published target, asset,
   build and SHA-256 by downloading the EXE. Set `GH_TOKEN` to avoid GitHub's
   anonymous rate limit. If it cannot check (rate limit, network), report that
   instead of waiting longer or retrying in a loop.

6. Sync the local checkout and the local files. Run `git fetch fork --tags`,
   then confirm that `HEAD`, `fork/smooth-nl`, and `release-<version>` all point
   at the same commit, that the branch is not ahead of or behind
   `fork/smooth-nl`, and that the working tree is clean. If the remote is ahead,
   fast-forward with `git merge --ff-only fork/smooth-nl`; if that fails, stop
   and report what differs. Confirm that `build/local/` holds
   `DGscope-<version>-windows-x64.exe` and `DGscope-<version>-android-panel.apk`;
   if one is missing, run
   `make sync-local VERSION=<version>`. The user starts the EXE from that
   folder, so do not move or delete it.
7. Report the release URL, the EXE URL, the version, the SHA-256, the local
   files in `build/local/`, and any checks that could not be run.

A publish request authorizes the commit of the pending work, the next version
bump, the release tag, the push needed to publish the EXE, and the sync of the
local branch with the remote. Do not bump the version for ordinary changes. If the
tag workflow fails, diagnose and fix it; do not describe the work as published
until the release and its asset are verified. Interface text stays Dutch; code,
comments, and commit messages stay English. Code signing is not part of this
project.

## Phone app (Android)

This section is the handover for the follow-up thread **dgscope followup**.

- **Source**: two Gradle modules under `android/`. `panel` is the portrait
  front panel (`nl.dgscope.remote.panel`), and `shared` holds the protocol,
  socket, connect dialog, scanner, keys, CRT effect and chalk layer. The wide
  landscape app was removed in 1.40; the panel app is the only phone app.
  Interface text is Dutch; code and comments are English. Build with
  `cd android && ./gradlew assembleDebug` (JDK 17, `JAVA_HOME` to the Android
  Studio JBR, SDK in `C:/Android/Sdk`). The APK lands in
  `panel/build/outputs/apk/debug/panel-debug.apk`.
- **Tube and chalk** (`shared/.../CrtEffect.kt`, `NotesOverlay.kt`):
  `CrtScreen` scales the whole picture from a dot to a line to the open image
  (720 ms) and back on close (560 ms). Keep the timing near that; a long effect
  feels broken. The chalk key sends `stop` before it opens, so the trace under
  the strokes does not move; the eraser cuts points out of the strokes and
  keeps the rest. The panel app uses both files.
- **Time base while stopped**: `FramePump::stepTimeScale` returns when the meter
  is not running, so the time/div only changes during RUN. The app shows
  "Druk op START om de tijd/div te wijzigen." in that case. Do not remove that
  guard without testing the held record and the window logic.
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
  `run-as nl.dgscope.remote.panel`. Drive the app with `adb shell input tap` and
  `exec-out screencap`. The MCP endpoint on the same port (`set_channel`,
  `set_timebase`) prepares a screenshot with both traces.
- **Release screenshot**: `docs/beta/android-panel.png` (1080 wide, scaled from
  a 1440 by 3120 capture, the panel app) from the emulator, with both traces of
  the app's own meter (VIRTUAL) and the readouts. `make phone-shot` starts the
  app itself, fills in the address when the connect dialog shows, switches to
  VIRTUAL and writes that file. It keeps the old picture when the screen shows
  no measurement. It then opens SETTINGS and writes
  `docs/beta/android-settings.png` at the same size, so the two pictures in the
  README match.

## Release trap

`tools/release.sh` stops with "tag release-<version> already exists" when a
stale local tag is left from an earlier attempt. The prepared commit is kept:
delete the tag (`git tag -d release-<version>`), tag that commit
(`git tag -a release-<version> -m "DGscope <version>" HEAD`) and push the branch
and the tag. `.local/` is ignored; the script runs `git add -A`.
