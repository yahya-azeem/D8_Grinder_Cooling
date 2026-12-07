#!/usr/bin/env bash
# Rebuild the sketch PDF/PNG and the five-slide deck PDF.
set -euo pipefail
cd "$(dirname "$0")/.."

CHROME="${CHROME:-$HOME/.local/bin/chromium}"

rsvg-convert -f pdf -o docs/Design_Sketch.pdf docs/Design_Sketch.svg
rsvg-convert -f png -w 1600 -o docs/Design_Sketch.png docs/Design_Sketch.svg

"$CHROME" --headless --no-sandbox --disable-gpu --no-pdf-header-footer \
  --print-to-pdf=docs/D9_Five_Slide_Deck.pdf "file://$PWD/docs/D9_Deck.html"

# Optional: auto-advance every 18 s (needs pikepdf).
if python3 -c "import pikepdf" >/dev/null 2>&1; then
  python3 tools/set_slide_timing.py docs/D9_Five_Slide_Deck.pdf 18
else
  echo "note: pikepdf missing; set slide timing manually (15-20 s, loop)"
fi

echo "Built docs/Design_Sketch.pdf, docs/Design_Sketch.png, docs/D9_Five_Slide_Deck.pdf"
