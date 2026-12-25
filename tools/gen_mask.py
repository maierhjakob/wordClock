# -*- coding: utf-8 -*-
# Generate Wortuhr front mask SVG: 204x204 mm, 16x16 chars, 10 mm grid.
# White chars on black. '•' cells become minute dots (circles).

from layout_data import ROWS as rows

PAGE = 204.0        # mm
CELL = 10.0         # mm per LED
FIELD = 16 * CELL   # 160 mm
MARGIN = (PAGE - FIELD) / 2.0   # 22 mm
FONT = 6.3          # mm glyph size
DOT_R = 1.9         # mm minute-dot radius

def esc(c):
    return {"&": "&amp;", "<": "&lt;", ">": "&gt;"}.get(c, c)

parts = []
parts.append(
    f'<svg xmlns="http://www.w3.org/2000/svg" width="{PAGE}mm" height="{PAGE}mm" '
    f'viewBox="0 0 {PAGE} {PAGE}">')
parts.append('<title>Wortuhr Maske 16x16</title>')
# black background
parts.append(f'<rect x="0" y="0" width="{PAGE}" height="{PAGE}" fill="#000000"/>')

# group for glyphs
parts.append(
    '<g fill="#ffffff" font-family="Arial, Helvetica, sans-serif" '
    f'font-weight="bold" font-size="{FONT}" text-anchor="middle">')

for r, row in enumerate(rows):
    cy = MARGIN + r * CELL + CELL / 2.0
    for c, ch in enumerate(row):
        cx = MARGIN + c * CELL + CELL / 2.0
        if ch == "•":
            parts.append(f'<circle cx="{cx:.2f}" cy="{cy:.2f}" r="{DOT_R}"/>')
        else:
            parts.append(
                f'<text x="{cx:.2f}" y="{cy:.2f}" dominant-baseline="central">'
                f'{esc(ch)}</text>')
parts.append('</g>')
parts.append('</svg>')

import os
import sys

DEFAULT_OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                           "Wortuhr-Maske.svg")
out = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_OUT
with open(out, "w", encoding="utf-8") as f:
    f.write("\n".join(parts))
print("written:", out)
