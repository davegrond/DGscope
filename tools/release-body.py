#!/usr/bin/env python3
"""Compose the GitHub release body for a DGscope release.

Used by the tag workflow in .github/workflows/build.yml. The highlights live
in release/<version>.md; this script adds the standard intro, the Windows
screenshot, the highlights, the phone screenshot, the build link, the
download text and the checksum of each asset. Everything is one column, so
the page also reads well on a phone. A release carries two packages: the
standalone 64-bit executable for Windows 10 and 11, and the Android APK.

GitHub renders release bodies with hard line breaks, so the wrapped lines of
the notes file would each become a <br> and leave a ragged, half-empty
column. unwrap() joins them again before the HTML is built.
"""

import argparse
import html
import pathlib
import re
import sys

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8")

INTRO = (
    "DGscope is a bilingual oscilloscope, signal generator and multimeter for "
    "OpenOSC-equipped ZOYI ZT703S and ZT706S devices. Use the flag button to "
    "switch between **English and Dutch**."
)

DOWNLOAD = (
    "**Windows 10 and 11 (64-bit):** download the standalone executable and "
    "run it directly. Qt is built into the executable.\n\n"
    "**Android 8.0 and later:** download one of the two APKs and open it on "
    "the phone. `android` is the wide app in landscape; `android-panel` is the "
    "front panel in portrait, with knobs and keys. Allow installs from this "
    "app when the phone asks. The phone and the PC must be on the same "
    "network. Both APKs install side by side."
)


def unwrap(notes: str) -> list:
    """Join the wrapped lines of the notes into one line per paragraph or item."""
    blocks = []
    current = ""
    for raw in notes.splitlines():
        line = raw.strip()
        if not line:
            if current:
                blocks.append(current)
                current = ""
            continue
        if line.startswith("- ") or not current:
            if current:
                blocks.append(current)
            current = line
        else:
            current = f"{current} {line}"
    if current:
        blocks.append(current)
    return blocks


def inline(text: str) -> str:
    text = html.escape(text, quote=False)
    text = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", text)
    text = re.sub(r"`(.+?)`", r"<code>\1</code>", text)
    return text


def notes_markdown(notes: str) -> str:
    """Join the wrapped notes into markdown, one blank line between blocks."""
    out = []
    in_list = False
    for block in unwrap(notes):
        if block.startswith("- "):
            out.append(block)
            in_list = True
        else:
            if in_list:
                out.append("")
                in_list = False
            out.append(block)
            out.append("")
    while out and out[-1] == "":
        out.pop()
    return "\n".join(out)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--release", required=True, help="release version, such as 1.0")
    parser.add_argument("--sha", required=True, help="commit the screenshots come from")
    parser.add_argument("--run", required=True, help="URL of the build and package run")
    parser.add_argument("--version", required=True, help="app version, such as 0.1.8+smooth.nl.139")
    parser.add_argument("--asset-sha", required=True, help="SHA-256 of the Windows executable")
    parser.add_argument("--apk-sha", required=True, help="SHA-256 of the Android APK")
    parser.add_argument("--panel-apk-sha", required=True, help="SHA-256 of the panel APK")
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

    base = (
        "https://raw.githubusercontent.com/davegrond/DGscope/"
        f"{args.sha}/docs/beta/"
    )
    # One column: a phone shows a two-column table as a narrow strip of text.
    body = (
        f"{INTRO}\n\n"
        f"### New in DGscope {args.release}\n\n"
        f'<img src="{base}oscilloscope.png" alt="The complete DGscope window" width="100%">\n\n'
        f"{notes_markdown(notes)}\n\n"
        f'<img src="{base}android.png" alt="The wide phone app on Android" width="100%">\n\n'
        f'<img src="{base}android-panel.png" alt="The panel phone app on Android" width="100%">\n\n'
        f"[Build and package checks]({args.run})\n\n"
        "### Download\n\n"
        f"{DOWNLOAD}\n\n"
        f"Build: `{args.version}`  \n"
        f"Windows SHA-256: `{args.asset_sha}`  \n"
        f"Android SHA-256: `{args.apk_sha}`  \n"
        f"Android panel SHA-256: `{args.panel_apk_sha}`\n"
    )
    sys.stdout.write(body)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
