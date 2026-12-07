#!/usr/bin/env python3
"""Render a Markdown file to a printable PDF (chromium does the printing).

Usage: python3 tools/md_to_pdf.py docs/Test_Record.md docs/Test_Record.pdf
"""

import pathlib
import subprocess
import sys

import markdown

CSS = """
@page { size: Letter; margin: 0.6in; }
body { font-family: 'DejaVu Sans', Arial, sans-serif; color: #1f2933;
       font-size: 11px; line-height: 1.45; }
h1 { font-size: 22px; color: #14532d; margin: 0 0 6px; }
h2 { font-size: 15px; color: #14532d; margin: 18px 0 6px; }
table { border-collapse: collapse; width: 100%; margin: 6px 0 10px; }
th, td { border: 1px solid #cbd2d9; padding: 4px 6px; text-align: left; }
th { background: #ecfdf5; color: #14532d; }
code { background: #f0f4f8; padding: 1px 4px; border-radius: 3px; }
pre { background: #f0f4f8; color: #1f2933; border: 1px solid #cbd2d9;
      padding: 8px 10px; border-radius: 6px; font-size: 10px;
      white-space: pre-wrap; page-break-inside: avoid; }
pre code { background: transparent; color: inherit; }
blockquote { border-left: 3px solid #a7f3d0; margin: 8px 0; padding-left: 10px; color: #52606d; }
"""


def main(argv):
    if len(argv) != 3:
        print(__doc__.strip())
        return 1

    source = pathlib.Path(argv[1])
    target = pathlib.Path(argv[2])
    html = markdown.markdown(
        source.read_text(encoding="utf-8"),
        extensions=["tables", "fenced_code"],
    )
    page = f"<!doctype html><meta charset='utf-8'><style>{CSS}</style>{html}"
    temp = target.with_suffix(".html")
    temp.write_text(page, encoding="utf-8")

    chrome = str(pathlib.Path.home() / ".local/bin/chromium")
    subprocess.run(
        [
            chrome,
            "--headless",
            "--no-sandbox",
            "--disable-gpu",
            "--no-pdf-header-footer",
            f"--print-to-pdf={target}",
            f"file://{temp.resolve()}",
        ],
        check=True,
    )
    print(f"Built {target}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
