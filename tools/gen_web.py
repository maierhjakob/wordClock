# -*- coding: utf-8 -*-
"""Generate web/wortuhr.html -- a live preview of the panel in the browser.

Layout data and clock logic are injected into tools/web/template.html so the
page stays a single self-contained file with no external requests.

Usage:  python3 tools/gen_web.py [outfile]
"""

import json
import os
import sys

import segments
from layout_data import ROWS

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

S = segments.collect()

layout = {
    "grid": [list(row) for row in ROWS],
    "time": {name: list(seg) for name, seg in S["time"].items()},
    "ein": list(S["ein"]),
    "hours": [list(s) for s in S["hours"]],
    "greetings": {name: list(seg) for name, seg in S["greetings"].items()},
    "gute": list(S["gute"]),
    "weather": {name: list(seg) for name, seg in S["weather"].items()},
    "months": [list(s) for s in S["months"]],
    "days": {str(d): list(s) for d, s in S["days"].items()},
    "minuteDots": list(S["minute_dots"]),
    "numbers": [[v, [r, c, n]] for v, r, c, n in S["numbers"]],
    "tempUnit": list(S["temp_unit"]),
}

layout_json = json.dumps(layout, ensure_ascii=False, separators=(",", ":"))

with open(os.path.join(HERE, "web", "clock_words.js"), encoding="utf-8") as f:
    logic = f.read()

with open(os.path.join(HERE, "web", "template.html"), encoding="utf-8") as f:
    template = f.read()

for marker in ("/*__LAYOUT__*/", "/*__LOGIC__*/"):
    if marker not in template:
        raise SystemExit(f"template is missing the {marker} marker")

page = (template
        .replace("/*__LAYOUT__*/", f"const LAYOUT = {layout_json};")
        .replace("/*__LOGIC__*/", logic))

out_dir = os.path.join(ROOT, "web")
os.makedirs(out_dir, exist_ok=True)

path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(out_dir, "wortuhr.html")
with open(path, "w", encoding="utf-8") as f:
    f.write(page)
print("written:", path)

# Same data as a standalone file, so tools/verify_web.js can cross-check the
# JavaScript logic against the C++ simulator.
json_path = os.path.join(HERE, "web", "layout.json")
with open(json_path, "w", encoding="utf-8") as f:
    json.dump(layout, f, ensure_ascii=False, indent=1)
print("written:", json_path)
