# Project instructions

## "publiceer"

When the user writes **publiceer** (Dutch for "publish"), always run the complete
publish workflow. Do not skip a step or stop after a subset:

1. **Build** the app with `make -j4 BUILD=build/win` from the MSYS2 UCRT64 shell.
2. **Regenerate the screenshots** with `make -j4 BUILD=build/win screenshots`.
3. **Update the README**, including the download links (`make release-links BETA=<major.minor>`).
4. **Commit and push** every change produced by the previous steps, so the generated screenshots and README updates are included in the push.
5. **Sync with the local checkout** at `E:\NAS\Retrocomp\zoyi_gui`, so it points at the commit pushed in step 4.

Report the outcome of each step, including anything that failed or could not run.
