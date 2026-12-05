#!/usr/bin/env python3
"""Compose the GitHub release body for one DGscope beta platform.

Used by the tag workflow in .github/workflows/build.yml. The highlights live
in release/<beta>.md; this script adds the standard intro, screenshot, build
link, platform download text and asset checksum.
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

PLATFORMS = {
    "windows": {
        "download": "Download the standalone 64-bit executable and run it directly. "
                    "Qt is built into the executable.",
        "other": "Windows 7",
        "other_tag": "windows7",
    },
    "windows7": {
        "download": "Extract the entire ZIP and run DGscope.exe from the extracted "
                    "folder. Keep the Qt 5 and MinGW DLLs and the plugin directories "
                    "beside the executable.",
        "other": "Windows 10 and 11",
        "other_tag": "windows",
    },
}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--beta", required=True, help="beta number, such as 1.17")
    parser.add_argument("--platform", required=True, choices=sorted(PLATFORMS))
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

    platform = PLATFORMS[args.platform]
    body = (
        f"{INTRO}\n\n"
        f"### New in Beta {args.beta}\n\n"
        f"{notes}\n\n"
        f"![The complete DGscope window](https://raw.githubusercontent.com/davegrond/DGscope/"
        f"{args.sha}/docs/beta/oscilloscope.png)\n\n"
        f"[Build and package checks]({args.run})\n\n"
        f"### Download\n\n"
        f"{platform['download']}\n\n"
        f"[Get DGscope Beta {args.beta} for {platform['other']}]"
        f"(https://github.com/davegrond/DGscope/releases/tag/"
        f"beta-{args.beta}-{platform['other_tag']})\n\n"
        f"Build: `{args.version}`  \n"
        f"SHA-256: `{args.asset_sha}`\n"
    )
    sys.stdout.write(body)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
