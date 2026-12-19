# DGscope — handover for a new AI session

Read this file first. It applies to the whole repository. Work from the user's latest request. A handover, a question or a request for advice does not authorize a release. Speak Dutch to Dave unless asked otherwise. Keep source, comments, commits, release notes and README in English. Use Dutch UI strings and maintain the English desktop translations in `ui/english.json`.

## Start here

The working Windows checkout is `E:\NAS\Retrocomp\zoyi_gui`. Use the real checkout on `smooth-nl`. Its tracking branch and **only publication destination** are `fork/smooth-nl` at [davegrond/DGscope](https://github.com/davegrond/DGscope/tree/smooth-nl). On this machine `origin` is upstream. Never use a bare push, push upstream, sync the fork automatically or merge upstream wholesale. If asked to compare, inspect differences and port only agreed changes. Keep upstream references out of README prose and preserve licences and attribution.

For a new machine with no checkout, clone with `git clone --origin fork --branch smooth-nl https://github.com/davegrond/DGscope.git zoyi_gui`. Adjust paths to that machine. If the AI only has GitHub access, state that limitation and distinguish remote checks from local ones. Do not claim a local build or sync without access.

Run from PowerShell in the project root. Confirm the remote before fetching.

```powershell
Set-Location -LiteralPath 'E:\NAS\Retrocomp\zoyi_gui'
git rev-parse --show-toplevel
git status -sb
git remote -v
git branch -vv
git log -3 --oneline
Get-Content core/version.h
git fetch fork --tags
git rev-list --left-right --count HEAD...fork/smooth-nl
```

The two counts are local-only and remote-only commits. On smooth-nl, when clean and only behind, use `git merge --ff-only fork/smooth-nl`. For divergence, inspect `git log --left-right --oneline HEAD...fork/smooth-nl` and report conflicts before proceeding with publication. Preserve unrelated edits and local commits. Avoid blind reset, clean, stash, rebase, force-push or tag replacement. Check staged and untracked files too. Never display or commit credentials, private attachments, signing files or local machine settings. Keep scratch output under ignored `build/` or `.local/`.

**Last verified baseline, 19 December 2026** — [2.50](https://github.com/davegrond/DGscope/releases/tag/2.50-windows), build 315, commit `d16d8a2`, 168 decoder tests with 6,610 checks and 64 regressions passed. Both assets were downloaded and verified. Seven Android screenshots were refreshed on the emulator. No physical meter or analyzer test was performed. This is a historical checkpoint. Read `core/version.h`, `CHANGELOG.md`, the latest `release/*.md`, Git history and [Releases](https://github.com/davegrond/DGscope/releases) for current state. Never reuse an example version blindly.

```mermaid
flowchart LR
    A[Read task and checkout] --> B[Inspect affected paths]
    B --> C[Implement and test]
    C --> D{Publish requested?}
    D -->|No| E[Report changes and checks]
    D -->|Yes| F[Commit and push notes and code]
    F --> G[make publish]
    G --> H[Verify Git and local downloads]
```

## Product decisions to preserve

- DGscope is a Windows 10/11 x64 oscilloscope application for ZOYI ZT703S / ZT706S running recent OpenOSC, with an Android portrait remote panel. Target the latest OpenOSC installed on the meter. Keep firmware, desktop and APK versions distinct. Never flash or write to a physical recovery drive during routine testing.
- Keep the single portable Windows EXE. Embed runtime data and artwork via `ui/displays.qrc`. The user starts the verified EXE from `build/local/`. Leave those files in place. `build/win/` contains developer binaries.
- Preserve the narrow instrument sidebar, brushed metal, embossed branding, recessed scope, realistic on/off LEDs, theme-appropriate LCDs, aligned icons and centred captions. Preserve the existing layout rather than introducing a compact workbench or more cards. Use the existing resizable instrument windows with minimize, maximize and close controls. Check light, dark and black themes, small windows, scaling and both languages.
- Keep European IEC-style tool schematics, including rectangular resistors. Keep manual inputs and physical scope/DMM measurement options. **Terminal** decodes UART RX from a probe, not a COM-port terminal. **Ulegqin** opens the separate eight-channel analyzer using supported FX2 hardware and external sigrok-cli. Keep settings accessible without scrolling and let long decoding results scroll. MCP belongs near server settings.
- Database work should retain family and global search, pin selection, top/bottom orientation and offline use. The latest controller request excluded expected waveforms. Preserve existing retro test plans. Interactive motherboards and further home-computer expansion are outside the current plan. Do not treat old ideas as pending orders.
- Give short Dutch updates at meaningful stages. For development work include the plan and a simple workflow. Use a compact Mermaid diagram for nontrivial plans when useful. Never turn off the screens unless Dave explicitly requests it.

## Where to change things

| Area | Start with |
| --- | --- |
| Startup, layout, controls, rendering | `main.cpp`, `ui/startupsplash.cpp`, `ui/mainwindow*.cpp`, `ui/controldock.cpp`, `ui/waveview*.cpp`, `ui/measbar.cpp`, `ui/instrumentwindow.cpp` |
| Themes, assets and language | `ui/theme.cpp`, `ui/language.cpp`, `ui/english.json`, `ui/displays.qrc`, shared `android/shared/src/main/resources/dgscope-palettes.json` |
| Connection, SCPI and acquisition | `core/scopeports.cpp`, `core/scpiclient.cpp`, `core/framepump.cpp`, `core/virtualmeter.cpp`, `core/linkdiagnostics.cpp` |
| Measurements and instruments | `core/measure*.cpp`, `core/meas*.cpp`, `core/logiclevel.cpp`, `core/ripple.cpp`, `ui/dmmpanel.cpp`, `ui/genpanel.cpp`, `ui/analysispanel.cpp` |
| Protocols, terminal, analyzer, video | `core/decode*.cpp`, `ui/*decoderpanel.cpp`, `ui/terminal.cpp`, `ui/logicanalyzer.cpp`, `core/logiccsv.cpp`, `core/composite.cpp`, `ui/video*.cpp` |
| Toolset and component tester | `ui/toolset.cpp`, `ui/toolcatalog.cpp`, `ui/toolschematics.cpp`, `ui/schematics_*.cpp`, `ui/icbrowser.cpp`, `core/icprofile.cpp`, `ui/icdiagram.*`, `ui/iccontroller.h`, `ui/icboards.h`, `ui/icsignal.h` |
| Remote control, export, maintenance | `core/remote*.cpp`, `core/mcpserver.cpp`, `ui/serverdialog.cpp`, `ui/mainwindow_exports.cpp`, `core/firmware*.cpp`, `core/updatecheck.cpp` |
| Tests and delivery | `tests/dgscope_regressions.cpp`, decoder cases under `tests/`, `Makefile`, `tools/`, `.github/workflows/build.yml` |

## Local Windows build and checks

Use MSYS2 **UCRT64**, C++17, GCC, GNU Make and static Qt 6 under `/ucrt64/qt6-static`. On a fresh installation inspect and run `bash setup_msys2.sh` once in UCRT64. It updates MSYS2 packages. Do not rerun it on a working installation for routine builds. Keep Git for Windows and Python 3 available. This PowerShell helper runs subsequent Bash examples from the checkout and propagates failures.

```powershell
function Invoke-DGscopeUcrt {
    param([Parameter(Mandatory)][string]$Command)
    $env:MSYSTEM = 'UCRT64'
    $env:CHERE_INVOKING = '1'
    $prefix = 'export PATH="$PATH:/c/Program Files/Git/cmd:/c/Python314"; '
    & 'E:/msys64/usr/bin/bash.exe' -lc ($prefix + $Command)
    if ($LASTEXITCODE -ne 0) { throw "UCRT64 failed ($LASTEXITCODE)" }
}
Invoke-DGscopeUcrt 'pwd && command -v make g++ git python && make check-version check-release-links'
```

Use the following commands directly in UCRT64 or pass one at a time to the helper.

```bash
make -j4 all test
bash tools/test-ci.sh
git diff --check
git status -sb
```

- `make` builds `build/win/DGscope.exe` and `build/win/mcpstand.exe`. Wait for linking to finish before launching a binary. Close only your own running developer binaries if the linker reports a sharing violation. For a fresh build without deleting existing files use `make -j4 BUILD=build/check all test`.
- `make test` runs the decoder suite and Qt regressions without hardware. Add regression coverage for fixes. Use `make startup` for five launches, `make benchmark` for performance and `make soak SOAK_SECONDS=60` for a short simulator run when relevant. The default soak is 1,800 seconds and is not part of routine publication.
- New Qt `Q_OBJECT` headers need the applicable `MOC_HEADERS` lists. Keep resource prerequisites in `Makefile`, `Makefile.linux` and `Makefile.mac` in sync. Check `prl-libs.sh` for static link issues. Linux and macOS have separate targets, e.g. `make -f Makefile.linux` and `make -f Makefile.mac zip` on their hosts.
- Use the VIRTUAL meter for development. Distinguish simulator checks from USB, physical scope, meter, analyzer and firmware tests. Document anything untested. Avoid exposing a server on the LAN for local testing.

## Offline IC and controller data

Read [data/ic/README.md](data/ic/README.md) and [data/ic/LICENSE.txt](data/ic/LICENSE.txt) first. The application is MIT. Embedded data and artwork have their own attribution and licence requirements. Retain the KiCad exception where applicable, CC BY-SA notices and ST's BSD notice.

- At 2.50 there are 4,308 classic entries in `chips.json` and 1,244 mappings in `controllers.json` (5,552 total). The controller row adds an eighth field of normalized top-view pad coordinates. The browser uses that distinction. Keep physical order, labels and hit testing together. Mirror the selected physical contact when switching views.
- Edit `tools/import_ic.py` or `tools/import_controllers.py` as appropriate, regenerate the affected JSON and review the diff. Regenerate classic data first if both change. The controller importer uses classic IDs to avoid duplicates. See the data README for pinned revisions and positional arguments. Use Python 3 with PyYAML for classic data and sexpdata for controllers. Existing local inputs are caches, never required at runtime.
- Example for this PC in PowerShell, only when changing controller data and after verifying the four input directories and Python dependency. The last directory contains ST open pin data.

```powershell
$env:PYTHONPATH = 'build/py249'
python -X utf8 tools/import_controllers.py build/k10symbols/usr/share/kicad/symbols build/k10footprints/usr/share/kicad/footprints build/esp249 build/st250
git diff --stat -- data/ic
```

- Verify against manufacturer diagrams for the exact board, package, revision and viewing direction. Distinguish diagram positions, actual pin numbers and GPIO identities. Supply voltage, input limits and absolute maximum ratings are different. Never infer 5 V tolerance from a 5 V power pin. Mark unknown details explicitly. Alternate functions depend on firmware. The drawings are schematic and may omit auxiliary connectors. M5Stack Atom views show Grove cable order. LILYGO T-Display-S3 uses schematic P2/P1 order.
- Test search, family filters, switching between legacy and mapped parts, both views, long aliases, pin hits, board info and empty results. Keep counts, credits and README examples current. `tools/check_ic_links.py` checks classic links by default and accepts a JSON URL list with `--input`. This is a separate network audit.

## Android and documentation screenshots

Only the portrait `android/panel` app ships (`nl.dgscope.remote.panel`). The landscape app was removed in 1.40. `android/shared` contains the protocol, socket, connection dialog, scanner, keys, CRT and notes overlay. Check both modules for changes to shared protocol or palettes.

Local PowerShell build from the root. CI uses Temurin 17, Android platform 36 and build-tools 36.0.0. This machine's Android Studio JBR reported Java 21 at handover. Check `gradlew.bat --version` if environments differ. Use JDK 17 for CI parity.

```powershell
$env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr'
$env:ANDROID_HOME = 'C:\Android\Sdk'
$adb = "$env:ANDROID_HOME\platform-tools\adb.exe"
$emulator = "$env:ANDROID_HOME\emulator\emulator.exe"
Push-Location android
try {
    .\gradlew.bat --no-daemon assembleDebug
    if ($LASTEXITCODE -ne 0) { throw 'Android build failed' }
} finally { Pop-Location }
& $emulator -list-avds
& $adb devices
```

For emulator checks, reuse the dedicated `dgscope` AVD or launch it in a separate session. Wait until `sys.boot_completed` returns 1. Replace the sample serial with the one from `adb devices`. Use a matching debug APK for changed code, or the verified panel APK for unchanged code. Debug and release signatures may differ. Never uninstall or clear a user's app to work around that.

```powershell
Start-Process -FilePath $emulator -ArgumentList '-avd dgscope -no-window -no-audio -no-boot-anim -no-snapshot -gpu swiftshader_indirect' -WindowStyle Hidden
& $adb devices
$serial = 'emulator-5554'
& $adb -s $serial shell getprop sys.boot_completed
& $adb -s $serial install -r android/panel/build/outputs/apk/debug/panel-debug.apk
& $adb -s $serial shell am start -W -n nl.dgscope.remote.panel/.MainActivity
$env:ANDROID_SERIAL = $serial
```

- For a live protocol test run `build/win/mcpstand.exe --port 8733` in another UCRT64 session. It opens the virtual meter automatically. Default port without the option is 8731. Use `& $adb -s $serial reverse tcp:8733 tcp:8733` and connect the panel to `127.0.0.1:8733`. Inspect `http://127.0.0.1:8733/api/v1/info`. MCP tools include `set_channel` and `set_timebase`. Only use `--lan` deliberately on a trusted network because the stand has no password. Remove your tunnel with `& $adb -s $serial reverse --remove tcp:8733` and stop your test stand afterwards.
- For debug-only automation, the panel stores the address in the `host` key of `shared_prefs/dgscope.xml`. Use `adb shell run-as nl.dgscope.remote.panel` on a debuggable emulator installation and preserve other preferences. Use `adb shell input tap` and `adb exec-out screencap -p` for interactive checks. Target the intended emulator explicitly.
- Preserve the RUN guard in `FramePump::stepTimeScale` and the stopped-timebase hint. Retest held records and window logic before changing it. Keep the CRT open/close timing near 720/560 ms in `CrtEffect.kt`. Chalk sends stop before drawing. The eraser in `NotesOverlay.kt` removes intersecting stroke sections.
- The adaptive launcher icon uses `mipmap-anydpi-v26` and density-specific foreground PNGs from `packaging/DGscope.png`. Centre the cropped screen at 264/432 (66/108 safe zone). Check `aapt2 dump badging` and emulator App info. An older installed icon can appear during installation.
- `make screenshots` runs `panel-shot`, `app-shot`, `gallery-shot`, `dialog-shot` and `phone-shot`. Desktop captures use simulated data under `docs/beta/` and `docs/beta/nl/`. Use the Makefile commands as recipes for new captures. For a preview outside tracked docs run `make build/win/appshot.exe` followed by `./build/win/appshot.exe --theme night --lang nl --gates --chip "LILYGO T-Display-S3" --points --out build/board-preview.png`.
- For refreshed Android pictures keep the emulator running through `make publish`. `tools/phone-shot.sh` uses emulator previews with VIRTUAL traces, 1440 × 3120 scaled to 1080 wide. Check all seven `docs/beta/android-*.png` files (panel, settings, generator, DMM, light, dark mode and navy). The physical-device path differs and may change app state. Prefer the dedicated emulator. Without a device old images can be retained. Read the log and inspect the actual diff before claiming renewal. Shut down only the emulator you launched with `& $adb -s $serial emu kill`, then clear the session's temporary device selection.

## Git and GitHub delivery

For ordinary development, do not bump the version. A commit-only request means commit the requested files locally. A push request means push the agreed commits to `fork smooth-nl`. **Publiceer**, **publish**, **release** or equivalent shipment instructions authorize the whole release sequence below, including commits, version bump, tag, pushes, verification and local sync. Do not stop at the source push or ask for a second approval.

### Before publication

1. Review `git status --short`, `git diff` and `git diff --cached`. Run the relevant tests above, including the Android build when affected. Check screenshot changes visually. Keep unrelated work out of the release. The release script runs `git add -A` and requires a clean tree. Resolve unexpected files without discarding user edits.
2. Select the next unused two-part version from the actual current version and remote tags. Example below uses **2.51 only if 2.50 is still current**. In UCRT64 set `V=2.51` in the same shell for all following Bash blocks. The PowerShell helper starts a new shell per call, so include the assignment in each call if using it. Check `git ls-remote --tags fork "refs/tags/release-$V" "refs/tags/$V-windows"` and `git tag --list "release-$V" "$V-windows"`. Investigate existing tags before continuing.
3. Stage explicit paths with `git add -- path1 path2` using real names. Check `git diff --cached --stat` and `git diff --cached --check`. Commit the change in English with what and why, then push. **Only for the source commit immediately preceding a requested publication** use the exact separate trailer below. Never use it on an ordinary push. Skip empty source commits.
4. Write concise English highlights for actual changes in `release/$V.md`. Commit and push that file separately before running the release script. A notes-only Markdown push needs no trailer. Do not hand-edit generated release data.

```bash
# After staging and reviewing the source, replace the example subject.
git commit -m "Describe the change and its purpose" -m "DGscope-CI: release-prep" &&
git push fork smooth-nl

# After writing the release notes.
git add -- "release/$V.md" &&
git diff --cached --check &&
git commit -m "Document DGscope $V release highlights" &&
git push fork smooth-nl
git status -sb
```

### Publish once from UCRT64

Run only after both pushes succeeded and the tree is clean. For a planning check use `bash tools/release.sh "$V" --dry-run` after the notes are committed and pushed. This checks prerequisites but does not build. For actual delivery run the following and keep the process alive through verification.

```bash
mkdir -p build
set -o pipefail
make publish VERSION="$V" 2>&1 | tee "build/publish-$V.log"
```

- `tools/release.sh` checks the version format, highlights, clean tree, branch, remote match, tags, `tools/check-version.sh` and `tools/release-links.sh --check`. It increments the build in `core/version.h`, updates all three version strings and README downloads, runs `make -j4 all test`, generates screenshots, prepends the changelog, commits, makes the annotated `release-X.Y` tag and atomically pushes branch and tag.
- `make release` stops after preparation and push. `make publish` also invokes `tools/verify-release.sh --keep build/local`. It waits for the public release (default 900 seconds), verifies the target and both actual downloads, compares sizes and SHA-256 values and copies the files into `build/local/`. Do not start another polling loop, a second publication or a manual upload while it runs.
- The trigger tag is `release-X.Y`. The user-facing release is `X.Y-windows` and includes both Windows and Android. The two tag names serve different purposes.

### GitHub Actions

Read [build.yml](.github/workflows/build.yml), [CI selection](tools/ci-targets.sh), [Actions](https://github.com/davegrond/DGscope/actions/workflows/build.yml) and [Releases](https://github.com/davegrond/DGscope/releases). Use the run for the correct event, commit and tag. The branch run and tag run can have different results.

- Pushes on `smooth-nl` and `main`, pull requests, `release-*` tags and manual dispatch trigger the workflow. The `readme-links` job tests selection and retries and checks README labels against URLs. Path selection can skip Windows or Android. Markdown-only pushes normally skip both. The exact publication trailer on a `smooth-nl` push defers compilation to the mandatory tag run. Fork PRs skip signing. Manual dispatch also runs macOS and Linux jobs. A skipped job is not a failure.
- Windows builds, runs tests, renders screenshots and checks EXE version resources. Android builds a signed panel APK with Gradle `assembleRelease`, version/build properties and `apksigner verify`. Keep `ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS` and `ANDROID_KEY_PASSWORD` in GitHub secrets. The runner writes `android/release/dgscope-upload.jks` temporarily. Never print those values or replace the signing identity. Windows Authenticode signing is outside this project.
- Only a release tag runs `publish` after the required jobs. It uses `tools/release-body.py`, creates a draft, checks the target commit, uploaded state, size and digest of both assets, then makes the verified draft public. Never bypass these checks.

### Failure recovery

- **Before the release commit** — inspect the first real error in the log. The script attempts to restore tracked version, README, changelog and screenshot changes on failure. Inspect status and new files. Fix the cause, retest, commit and push required changes. Reuse an unclaimed version only after checking local and remote tags.
- **Prepared commit retained** — if the atomic push failed, verify that the local tag resolves to the prepared commit and neither remote tag is in conflict. Retry `git push --atomic fork smooth-nl "release-$V"` and follow with `make sync-local VERSION="$V"`. Do not increment the version again.
- **Stale local tag** — compare `git show --no-patch "release-$V"`, `git log -1` and both remote refs. Only if the tag is demonstrably stale, local-only, both remote refs are absent and HEAD is the correct prepared commit, record its old SHA, remove that one local tag with `git tag -d "release-$V"` and recreate it with `git tag -a "release-$V" -m "DGscope $V" HEAD`. Then use the atomic push above. Never move or delete a published tag.
- **Failed tag job** — open the failed step in Actions. If GitHub CLI is available use `gh run view RUN_ID --repo davegrond/DGscope --log-failed`. Inspect the first compiler, SDK, signing, network or verification error. Fix reproducible errors at source. Retry the failed jobs for transient failures on the same SHA. A source fix requires a new commit and an unused version if the old tag is already remote. A branch push cannot repair the old tag. Keep the release pending until the correct public artifacts verify.
- **Late publication, expired credentials or HTTP 403** — check the matching workflow and release once. Use an existing authenticated session or securely supplied `GH_TOKEN` or `GITHUB_TOKEN` if available. Report missing access. Once public, run `make sync-local VERSION="$V"` to resume verification and download without republishing. If the running EXE is locked, preserve it and coordinate closing it. An extra `make verify-release VERSION="$V"` is optional only on request or if the upload is doubtful (default wait 120 seconds). Do not let an optional check hold up a completed release.

### Final confirmation

```bash
git fetch fork --tags
git rev-parse HEAD fork/smooth-nl "release-$V^{commit}"
git rev-list --left-right --count HEAD...fork/smooth-nl
git status -sb
sha256sum "build/local/DGscope-$V-windows-x64.exe" "build/local/DGscope-$V-android-panel.apk"
```

Expect three equal commit IDs, counts `0 0`, a clean tree and both hashes equal to the verified release output. If remote advanced, apply the fast-forward rules above and report any difference from the release commit. If either file is missing, use `make sync-local VERSION="$V"`. Never substitute locally compiled binaries for the downloaded artifacts.

Report in Dutch with actual version, build, commit, test results, limitations, both SHA-256 values, release page, direct downloads and clickable absolute local paths. Expand X.Y in these templates.

- `https://github.com/davegrond/DGscope/releases/tag/X.Y-windows`
- `https://github.com/davegrond/DGscope/releases/download/X.Y-windows/DGscope-X.Y-windows-x64.exe`
- `https://github.com/davegrond/DGscope/releases/download/X.Y-windows/DGscope-X.Y-android-panel.apk`
- `E:/NAS/Retrocomp/zoyi_gui/build/local/DGscope-X.Y-windows-x64.exe`
- `E:/NAS/Retrocomp/zoyi_gui/build/local/DGscope-X.Y-android-panel.apk`
