#!/usr/bin/env python3
"""Compose the GitHub release body for a DGscope release.

Used by the tag workflow in .github/workflows/build.yml. The highlights live
in release/<version>.md; this script adds the standard intro, screenshot, build
link, download text and asset checksum. DGscope ships one Windows package:
the standalone 64-bit executable for Windows 10 and 11.
"""

import argparse
import pathlib
import sys

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

INTRO = (
    "DGscope is a bilingual oscilloscope, signal generator and multimeter for "
    "OpenOSC-equipped ZOYI ZT703S and ZT706S devices. Use the flag button to "
    "switch between **English and Dutch**."
)

DOWNLOAD = (
    "Download the standalone 64-bit executable for Windows 10 and 11 and run "
    "it directly. Qt is built into the executable."
)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--release", required=True, help="release version, such as 1.0")
    parser.add_argument("--sha", required=True, help="commit the screenshots come from")
    parser.add_argument("--run", required=True, help="URL of the build and package run")
    parser.add_argument("--version", required=True, help="app version, such as 0.1.8+smooth.nl.139")
    parser.add_argument("--asset-sha", required=True, help="SHA-256 of the attached asset")
    parser.add_argument("--notes", required=True, help="release highlights file")
    args = parser.parse_args()

    notes_path = pathlib.Path(args.notes)
    if not notes_path.is_file():
        print(f"release-body: no notes at {notes_path}", file=sys.stderr)
        return 2
    notes = notes_path.read_text(encoding="utf-8").strip()
    if not notes:
        print(f"release-body: {notes_path} is empty", file=sys.stderr)
        return 2

    body = (
        f"{INTRO}\n\n"
        f"### New in DGscope {args.release}\n\n"
        f"{notes}\n\n"
        f"![The complete DGscope window](https://raw.githubusercontent.com/davegrond/DGscope/"
        f"{args.sha}/docs/beta/oscilloscope.png)\n\n"
        f"[Build and package checks]({args.run})\n\n"
        f"### Download\n\n"
        f"{DOWNLOAD}\n\n"
        f"Build: `{args.version}`  \n"
        f"SHA-256: `{args.asset_sha}`\n"
    )
    sys.stdout.write(body)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
