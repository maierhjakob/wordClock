# -*- coding: utf-8 -*-
"""Word coordinates, derived from the shared layout grid.

Consumed by gen_layout.py (emits C++) and gen_web.py (emits JSON for the web
preview), so the firmware and the browser can never disagree about where a
word sits.
"""

from layout_data import ROWS, SIZE, find

# (name, text, row-hint or None). The hint is only needed where a word occurs
# more than once in the grid -- ACHT is also inside NACHT, NACH inside NACHT.
TIME_WORDS = [
    ("ES",          "ES",          0),
    ("IST",         "IST",         0),
    # Two UHR cells: the clock lights whichever one follows the hour word in
    # reading order, so every hour reads "<hour> UHR" and never "UHR <hour>".
    ("UHR_UPPER",   "UHR",         6),
    ("UHR_LOWER",   "UHR",        14),
    ("MIN_FUENF",   "FÜNF",        0),
    ("MIN_ZEHN",    "ZEHN",        0),
    ("MIN_ZWANZIG", "ZWANZIG",     1),
    ("VIERTEL",     "VIERTEL",     3),
    ("DREIVIERTEL", "DREIVIERTEL", 3),
    # Reading order is what makes the layout work: VOR and NACH sit left of
    # HALB in row 2 ("fuenf vor halb drei"), VIERTEL left of UEBER in row 3
    # ("viertel ueber zehn").
    ("HALB",        "HALB",        2),
    ("VOR",         "VOR",         2),
    ("NACH",        "NACH",        2),
    ("UEBER",       "ÜBER",        3),
]

# Index 0 = 1 o'clock .. index 11 = 12 o'clock.
HOUR_WORDS = [
    ("EINS",  5), ("ZWEI",   5), ("DREI",  4), ("VIER",  5),
    ("FÜNF",  4), ("SECHS",  6), ("SIEBEN", 7), ("ACHT", 6),
    ("NEUN",  8), ("ZEHN",   8), ("ELF",   4), ("ZWÖLF", 7),
]

GREETINGS = [
    ("GUTEN",  "GUTEN",  9),
    ("MORGEN", "MORGEN", 9),
    ("TAG",    "TAG",   10),
    ("ABEND",  "ABEND", 10),
    ("NACHT",  "NACHT", 10),
]

WEATHER = [
    ("WARM", "WARM", 15),
    ("KALT", "KALT", 15),
]

MONTHS = ["JÄN", "FEB", "MÄR", "APR", "MAI", "JUN",
          "JUL", "AUG", "SEP", "OKT", "NOV", "DEZ"]

# Two-digit days: row and column of the digit pair. Verified against ROWS.
DAY_PAIRS = {
    10: (6, 5),  11: (1, 11), 12: (8, 4),  13: (2, 5),  14: (9, 5),
    15: (1, 7),  16: (7, 11), 17: (5, 4),  18: (2, 3),  19: (8, 12),
    20: (4, 6),  21: (9, 7),  22: (0, 6),  23: (7, 13), 24: (5, 14),
    25: (8, 14), 26: (1, 13), 27: (10, 9), 28: (8, 10), 29: (4, 4),
    30: (1, 9),  31: (6, 14),
}

MINUTE_DOT_ROW = 15


def seg(text, row=None):
    """(row, col, len) of `text` in the grid."""
    r, c = find(text, row)
    return r, c, len(text)


def digit_cell(d):
    """First cell holding digit `d`. Neighbouring digits stay dark, so an
    isolated position is not required."""
    ch = str(d)
    for r, line in enumerate(ROWS):
        c = line.find(ch)
        if c != -1:
            return r, c, 1
    raise KeyError(f"digit {d} not present in layout")


def minute_dots():
    """(row, col, len) of the four minute dots, after checking they are
    present and contiguous."""
    dots = [c for c in range(SIZE) if ROWS[MINUTE_DOT_ROW][c] == "•"]
    if len(dots) != 4:
        raise SystemExit(f"expected 4 minute dots in row {MINUTE_DOT_ROW}, found {dots}")
    if dots != list(range(dots[0], dots[0] + 4)):
        raise SystemExit(f"minute dots are not contiguous: {dots}")
    return MINUTE_DOT_ROW, dots[0], 4


def verify_days():
    """Every two-digit day must really spell that day in the grid."""
    problems = []
    for day, (r, c) in DAY_PAIRS.items():
        got = ROWS[r][c:c + 2]
        if got != f"{day:02d}":
            problems.append(f"day {day}: grid holds {got!r} at row {r} col {c}")
    if problems:
        raise SystemExit("layout verification failed:\n  " + "\n  ".join(problems))


def day_segment(day):
    """Days 1-9 are a single digit, 10-31 an adjacent pair."""
    if day < 10:
        return digit_cell(day)
    r, c = DAY_PAIRS[day]
    return r, c, 2


# Highest number the grid can spell as an adjacent digit pair.
MAX_NUMBER = 31


def number_spots():
    """Every place the grid spells a number 0..MAX_NUMBER, as
    (value, row, col, len). Single digits appear several times, so the
    temperature can usually dodge the day of month; pairs with a leading zero
    are skipped."""
    spots = []
    for r, line in enumerate(ROWS):
        for c in range(SIZE):
            if line[c].isdigit():
                spots.append((int(line[c]), r, c, 1))
            pair = line[c:c + 2]
            if len(pair) == 2 and pair.isdigit() and pair[0] != "0" \
                    and int(pair) <= MAX_NUMBER:
                spots.append((int(pair), r, c, 2))
    missing = set(range(MAX_NUMBER + 1)) - {v for v, *_ in spots}
    if missing:
        raise SystemExit(f"numbers not spelled anywhere in the grid: {sorted(missing)}")
    return sorted(spots)


def temp_unit():
    """The C of NACHT, lit as the unit next to the temperature -- the grid has
    no free C, and this one sits nearest the bottom of the panel."""
    r, c = find("NACHT", 10)
    assert ROWS[r][c + 2] == "C"
    return r, c + 2, 1


def collect():
    """Everything the generators need, as plain tuples."""
    verify_days()
    return {
        "time": {name: seg(text, row) for name, text, row in TIME_WORDS},
        "ein": seg("EIN", 5),
        "hours": [seg(text, row) for text, row in HOUR_WORDS],
        "greetings": {name: seg(text, row) for name, text, row in GREETINGS},
        "gute": (lambda s: (s[0], s[1], s[2] - 1))(seg("GUTEN", 9)),
        "weather": {name: seg(text, row) for name, text, row in WEATHER},
        "months": [seg(m) for m in MONTHS],
        "days": {d: day_segment(d) for d in range(1, 32)},
        "minute_dots": minute_dots(),
        "numbers": number_spots(),
        "temp_unit": temp_unit(),
    }
