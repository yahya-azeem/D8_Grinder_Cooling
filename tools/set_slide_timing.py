#!/usr/bin/env python3
"""Set slide auto-advance timing on the D9 PDF (optional).

Usage: python3 tools/set_slide_timing.py docs/D9_Five_Slide_Deck.pdf 18

Requires pikepdf (pip install pikepdf). Viewers that honour /Dur will advance
each slide automatically; looping is a viewer setting.
"""

import sys

import pikepdf


def main(argv):
    if len(argv) != 3:
        print(__doc__.strip())
        return 1

    path = argv[1]
    seconds = float(argv[2])

    with pikepdf.open(path, allow_overwriting_input=True) as pdf:
        for page in pdf.pages:
            page.obj["/Dur"] = seconds
            page.obj["/Trans"] = pikepdf.Dictionary(
                {"/S": pikepdf.Name("/Fade"), "/D": 1.0}
            )
        pdf.save(path)

    print(f"Set {seconds:g}s per slide on {path}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
