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
