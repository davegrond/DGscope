# Project instructions

## "publiceer"

When the user writes **publiceer** (Dutch for "publish"), always run the complete
publish workflow. Do not skip a step or stop after a subset:

1. **Commit and push** every pending change.
2. **Build** the app with `make -j4 BUILD=build/win` from the MSYS2 UCRT64 shell.
3. **Regenerate the screenshots** with `make -j4 BUILD=build/win screenshots`.
4. **Update the README**, including the download links (`make release-links BETA=<major.minor>`).
5. **Sync with the local checkout** at `E:\NAS\Retrocomp\zoyi_gui`, so it matches the pushed commit.

Report the outcome of each step, including anything that failed or could not run.
