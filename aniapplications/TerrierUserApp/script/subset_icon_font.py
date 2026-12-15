#!/usr/bin/env python3
"""
@file      script/subset_icon_font.py
@brief     Rebuilds qml/fonts/Awesome_6_Pro_Regular.otf with only the icons the app uses.
@details   The full Font Awesome 6 Pro Regular font is about 3 MB; the app shows a few
           dozen icons. This script scans the QML, JS and C++ sources for icon code points
           (U+E000-U+F8FF, written raw or as \\uXXXX) and writes a subset font that keeps
           exactly those glyphs plus basic ASCII. Ligatures are dropped (the app never
           writes icon names as text).

           Run it after adding an icon to Styles.icons (a missing icon shows as a blank box):

               pip install fonttools
               git show 6de8dcb:aniapplications/TerrierUserApp/qml/fonts/Awesome_6_Pro_Regular.otf > full.otf
               python script/subset_icon_font.py full.otf

           The first argument is the full (original) font; the output replaces the
           font in qml/fonts unless --output is given.
@author    Gangadhar Thalange
@copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
"""

import argparse
import re
import sys
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTFont

APP_DIR = Path(__file__).resolve().parent.parent
SOURCE_DIRS = ("qml", "src", "include")
SOURCE_SUFFIXES = {".qml", ".js", ".cpp", ".h", ".json"}
PRIVATE_USE = range(0xE000, 0xF8FF + 1)
ESCAPE = re.compile(r"\\u([0-9a-fA-F]{4})")


def used_code_points():
    """Returns the private-use code points referenced anywhere in the app sources."""
    found = set()
    for directory in SOURCE_DIRS:
        for path in (APP_DIR / directory).rglob("*"):
            if path.suffix not in SOURCE_SUFFIXES:
                continue
            text = path.read_text(encoding="utf-8", errors="ignore")
            found.update(ord(ch) for ch in text if ord(ch) in PRIVATE_USE)
            found.update(int(m, 16) for m in ESCAPE.findall(text) if int(m, 16) in PRIVATE_USE)
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("@details")[0])
    parser.add_argument("full_font", help="Full (unsubset) Awesome_6_Pro_Regular.otf")
    parser.add_argument("--output", default=str(APP_DIR / "qml/fonts/Awesome_6_Pro_Regular.otf"))
    args = parser.parse_args()

    icons = used_code_points()
    cmap = TTFont(args.full_font).getBestCmap()
    missing = sorted(c for c in icons if c not in cmap)
    if missing:
        print("Not in the font:", ", ".join(f"U+{c:04X}" for c in missing), file=sys.stderr)
        return 1

    unicodes = ",".join(["U+0020-007E"] + [f"U+{c:04X}" for c in sorted(icons)])
    subset.main([
        args.full_font,
        f"--unicodes={unicodes}",
        "--layout-features=",
        "--name-IDs=*",
        "--name-languages=*",
        "--notdef-outline",
        f"--output-file={args.output}",
    ])
    print(f"{len(icons)} icons -> {args.output} ({Path(args.output).stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
