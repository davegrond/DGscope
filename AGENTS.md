# DGscope project instructions

## Publishing

When the user says **publiceer**, **publish**, **release**, or asks to ship the
current work, complete the whole release. Do not stop after committing and
pushing the source.

Work in the real checkout, not a temporary chat workspace. On this machine that
is `E:\NAS\Retrocomp\zoyi_gui`, on branch `smooth-nl`, with `fork` pointing at
`davegrond/DGscope`.

1. Make sure the working tree is clean and `HEAD` matches `fork/smooth-nl`.
2. Write the highlights for the next beta in `release/<beta>.md`, using the
   actual changes. Commit and push that note first: `tools/release.sh` refuses
   to run with a dirty tree.
3. From the UCRT64 shell, run:

       make publish BETA=<beta>

   This preflights the current tree, bumps `core/version.h`, points the README
   download links at the new beta, regenerates the screenshots, prepends
   `CHANGELOG.md`, builds, runs the regression tests, commits, tags
   `release-<beta>`, pushes the branch and tag, and then waits for and verifies
   the published GitHub release. `make release` only prepares and pushes; use
   `make publish` for a publish request.
4. Do not stop after the push. If `make publish` fails, diagnose it; a failed
   release is not complete. The workflow creates a private draft, verifies the
   attached EXE, and only then makes the release public.
5. Verify the published release, not only the local build:
   - the release targets the release commit;
   - `DGscope-beta-<beta>-windows-x64.exe` is attached;
   - the build number matches `ZOYI_GUI_VERSION`;
   - a fresh download has the SHA-256 published in the release notes.
6. Confirm that `HEAD`, `fork/smooth-nl`, and `release-<beta>` all point at the
   same commit and that the working tree is clean.
7. Report the release URL, the EXE URL, the version, the SHA-256, and any checks
   that could not be run.

A publish request authorizes the next beta bump, the release tag, and the push
needed to publish the EXE. Do not bump the version for ordinary changes. If the
tag workflow fails, diagnose and fix it; do not describe the work as published
until the release and its asset are verified. Interface text stays Dutch; code,
comments, and commit messages stay English. Code signing is not part of this
project.
