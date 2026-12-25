// Host-side renderer: prints what the panel would show, as ASCII.
// Build and run with:  pio run -e sim -t exec
//
// Without arguments it walks a full day in five-minute steps plus the
// in-between minutes, which is the quickest way to eyeball the dialect rules.
// With arguments it renders one moment:
//
//   .pio/build/sim/program 15 45 6 8    -> 15:45 on the 6th of August
//   .pio/build/sim/program text "Hallo"  -> a message, one picture per word

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../clock_words.h"
#include "../layout_grid.h"
#include "../letter_text.h"

namespace {

char canvas[GRID_SIZE][GRID_SIZE];

void reset() {
  for (int r = 0; r < GRID_SIZE; ++r) {
    for (int c = 0; c < GRID_SIZE; ++c) {
      canvas[r][c] = 0;
    }
  }
}

void apply(const RenderList& list) {
  for (uint8_t i = 0; i < list.size(); ++i) {
    const Segment& s = list[i].seg;
    for (uint8_t k = 0; k < s.len; ++k) {
      if (s.row < GRID_SIZE && (s.col + k) < GRID_SIZE) {
        canvas[s.row][s.col + k] = 1;
      }
    }
  }
}

// Lit cells keep their glyph, dark ones fade to a dot.
void draw() {
  for (int r = 0; r < GRID_SIZE; ++r) {
    for (int c = 0; c < GRID_SIZE; ++c) {
      const char* glyph = LAYOUT_GRID[r][c];
      if (canvas[r][c]) {
        printf("%s ", glyph);
      } else {
        printf("· ");
      }
    }
    printf("\n");
  }
}

// Reconstruct the sentence from the lit segments.
//
// Sorted by position, not by the order the code added them -- what matters is
// how the words read on the panel, top-left to bottom-right. A layout that
// puts HALB above VOR reads "fuenf halb vor drei" no matter how the firmware
// happens to iterate.
void printReading(const RenderList& list) {
  uint8_t order[MAX_RENDER_ITEMS];
  const uint8_t n = list.size();
  for (uint8_t i = 0; i < n; ++i) order[i] = i;

  for (uint8_t i = 1; i < n; ++i) {
    const uint8_t cur = order[i];
    const Segment& a = list[cur].seg;
    int8_t j = static_cast<int8_t>(i) - 1;
    while (j >= 0) {
      const Segment& b = list[order[j]].seg;
      const bool after = (b.row > a.row) || (b.row == a.row && b.col > a.col);
      if (!after) break;
      order[j + 1] = order[j];
      --j;
    }
    order[j + 1] = cur;
  }

  for (uint8_t i = 0; i < n; ++i) {
    const Segment& s = list[order[i]].seg;
    for (uint8_t k = 0; k < s.len; ++k) {
      printf("%s", LAYOUT_GRID[s.row][s.col + k]);
    }
    printf(" ");
  }
  printf("\n");
}

void render(int hour, int minute, int day, int month, float tempC, bool haveTemp) {
  RenderList list;
  buildTimeWords(hour, minute, list);
  buildMinuteDots(minute, list);
  buildGreeting(hour, list);
  buildDate(day, month, list);
  if (haveTemp) {
    buildWeather(tempC, 20.0f, 5.0f, list);
    if (buildTemperature(tempC, &SEG_DAYS[day], list)) {
      buildTempUnit(true, list);
    }
  }

  printf("\n== %02d:%02d  %02d.%02d", hour, minute, day, month);
  if (haveTemp) {
    printf("  %.1f C", static_cast<double>(tempC));
  }
  printf(" ==\n");
  printReading(list);
  reset();
  apply(list);
  draw();
}

}  // namespace

int main(int argc, char** argv) {
  if (argc == 3 && strcmp(argv[1], "text") == 0) {
    static LetterText text;
    text.set(argv[2]);
    reset();
    printf("cells");
    for (uint16_t i = 0; i < text.count(); ++i) {
      canvas[text.row(i)][text.col(i)] = 1;
      printf(" %d", text.row(i) * GRID_SIZE + text.col(i));
      if (text.endsPicture(i)) {
        printf("\n");
        draw();
        reset();
        if (i + 1 < text.count()) printf("cells");
      }
    }
    return 0;
  }
  if (argc >= 3) {
    const int hour = atoi(argv[1]);
    const int minute = atoi(argv[2]);
    const int day = (argc >= 4) ? atoi(argv[3]) : 6;
    const int month = (argc >= 5) ? atoi(argv[4]) : 8;
    const bool haveTemp = (argc >= 6);
    const float temp = haveTemp ? static_cast<float>(atof(argv[5])) : 0.0f;
    render(hour, minute, day, month, temp, haveTemp);
    return 0;
  }

  // Every five-minute step of one hour, to check the dialect wording.
  for (int m = 0; m < 60; m += 5) {
    render(15, m, 6, 8, 22.5f, true);
  }
  // The minute dots in between.
  for (int m = 16; m <= 19; ++m) {
    render(10, m, 6, 8, 2.0f, true);
  }
  // Hour rollover and the "ein Uhr" special case.
  render(13, 0, 1, 1, 0.0f, false);
  render(0, 0, 24, 12, 0.0f, false);
  render(23, 55, 31, 12, 0.0f, false);
  return 0;
}
