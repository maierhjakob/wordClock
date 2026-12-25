# -*- coding: utf-8 -*-
"""Single source of truth for the 16x16 word-clock layout.

Both the printable front mask (gen_mask.py) and the firmware word
coordinates (gen_layout.py) are generated from ROWS below. Never edit the
generated artefacts by hand -- change ROWS and re-run both generators.
"""

ROWS = [
    "ESKIST22FÜNFZEHN",
    "ZWANZIG15301126L",
    "VOR1813NACHNHALB",
    "DREIVIERTELPÜBER",
    "DREI2920FÜNFELFR",
    "EINS17VIERZWEI24",
    "SECHS10ACHTUHR31",
    "SIEBENZWÖLF1623T",
    "ZEHN12NEUN281925",
    "GUTEN1421MORGENK",
    "ABENDBTAG27NACHT",
    "MAIROKTBUFEBKXST",
    "LDEZTBAUGRJÄNKXF",
    "NOVDPAPRSJULURTB",
    "BLMÄRSSEPKJUNUHR",
    "WARMXB••••RSKALT",
]

SIZE = 16

for _i, _r in enumerate(ROWS):
    assert len(_r) == SIZE, f"row {_i} has {len(_r)} cells: {_r}"
assert len(ROWS) == SIZE


def find(text, row=None):
    """Locate `text` in the grid. Returns (row, col).

    Raises if the text is missing or ambiguous, so a typo can never
    silently produce a wrong LED range.
    """
    hits = []
    for r, line in enumerate(ROWS):
        if row is not None and r != row:
            continue
        start = line.find(text)
        while start != -1:
            hits.append((r, start))
            start = line.find(text, start + 1)
    if not hits:
        raise KeyError(f"{text!r} not found in layout"
                       + (f" (row {row})" if row is not None else ""))
    if len(hits) > 1:
        raise KeyError(f"{text!r} is ambiguous, found at {hits} -- pin it with row=")
    return hits[0]
