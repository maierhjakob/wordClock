#include "letter_text.h"

#include "layout_grid.h"

namespace {

constexpr uint16_t CELLS = GRID_SIZE * GRID_SIZE;
constexpr uint8_t MAX_PICTURE = 24;  // letters in one picture
// Words up to this length stay in one picture even if the last letters have
// to jump back up; the order they light in still spells the word.
constexpr uint8_t KEEP_TOGETHER = 16;
constexpr uint16_t UNREACHABLE = 0xFFFF;

// Reads one codepoint and advances `p`. Broken input yields U+FFFD and
// always moves on by at least one byte, never past the NUL.
uint32_t nextCodepoint(const char*& p) {
  const uint8_t lead = static_cast<uint8_t>(*p++);
  if (lead < 0x80) return lead;

  uint8_t extra;
  uint32_t cp;
  if ((lead & 0xE0) == 0xC0) {
    extra = 1;
    cp = lead & 0x1F;
  } else if ((lead & 0xF0) == 0xE0) {
    extra = 2;
    cp = lead & 0x0F;
  } else if ((lead & 0xF8) == 0xF0) {
    extra = 3;
    cp = lead & 0x07;
  } else {
    return 0xFFFD;
  }
  while (extra-- > 0) {
    if ((static_cast<uint8_t>(*p) & 0xC0) != 0x80) return 0xFFFD;
    cp = (cp << 6) | (static_cast<uint8_t>(*p++) & 0x3F);
  }
  return cp;
}

// The letter as printed on the mask, or 0 if it has none.
uint32_t maskLetter(uint32_t cp) {
  if (cp >= 'a' && cp <= 'z') cp -= 'a' - 'A';
  // Latin-1 lower case sits 0x20 above upper case, too (ä -> Ä).
  if (cp >= 0xE0 && cp <= 0xFE && cp != 0xF7) cp -= 0x20;

  if (cp == 'Q') return 'K';
  if (cp == 'Y') return 'I';
  if ((cp >= 'A' && cp <= 'Z') || (cp >= '0' && cp <= '9')) return cp;
  if (cp == 0xC4 || cp == 0xD6 || cp == 0xDC) return cp;  // Ä Ö Ü
  if (cp >= 0xC0 && cp <= 0xC5) return 'A';
  if (cp == 0xC7) return 'C';
  if (cp >= 0xC8 && cp <= 0xCB) return 'E';
  if (cp >= 0xCC && cp <= 0xCF) return 'I';
  if (cp == 0xD1) return 'N';
  if (cp >= 0xD2 && cp <= 0xD5) return 'O';
  if (cp >= 0xD9 && cp <= 0xDB) return 'U';
  return 0;
}

// How much the eye has to jump from one letter to the next.
uint16_t jumpCost(uint8_t from, uint8_t to) {
  const int rows = to / GRID_SIZE - from / GRID_SIZE;
  int cols = to % GRID_SIZE - from % GRID_SIZE;
  if (rows == 0) return cols == 1 ? 0 : 4 + cols;
  if (cols < 0) cols = -cols;
  return 10 + 4 * rows + cols;
}

}  // namespace

void LetterText::set(const char* utf8) {
  static uint32_t word[MESSAGE_MAX_BYTES];
  uint16_t len = 0;
  count_ = 0;

  while (*utf8 != '\0') {
    const uint32_t cp = nextCodepoint(utf8);
    if (cp <= ' ' || cp == 0xA0 || cp == '-' || cp == '/' || cp == 0x2013 || cp == 0x2014) {
      addWord(word, len);
      len = 0;
    } else if (cp == 0xDF) {  // ß
      if (len + 2 <= MESSAGE_MAX_BYTES) {
        word[len++] = 'S';
        word[len++] = 'S';
      }
    } else if (const uint32_t letter = maskLetter(cp)) {
      if (len < MESSAGE_MAX_BYTES) word[len++] = letter;
    }
  }
  addWord(word, len);
}

// Finds the cells with the smallest jumps, letter by letter: best[c] is the
// cheapest way to spell the word so far with its last letter in cell c.
void LetterText::addWord(const uint32_t* letters, uint16_t len) {
  static uint8_t previous[MAX_PICTURE][CELLS];
  static uint16_t best[CELLS];
  static uint16_t next[CELLS];
  static bool used[CELLS];  // lit earlier in this picture

  const bool together = len <= KEEP_TOGETHER;
  bool anyUsed = false;
  for (bool& u : used) u = false;

  while (len > 0) {
    uint8_t placed = 0;
    while (placed < len && placed < MAX_PICTURE) {
      bool any = false;
      for (uint16_t c = 0; c < CELLS; ++c) {
        next[c] = UNREACHABLE;
        if (used[c]) continue;
        const char* p = LAYOUT_GRID[c / GRID_SIZE][c % GRID_SIZE];
        if (nextCodepoint(p) != letters[placed]) continue;
        if (placed == 0) {
          next[c] = 0;
        } else {
          for (uint16_t b = 0; b < c; ++b) {
            if (best[b] == UNREACHABLE) continue;
            const uint16_t cost = best[b] + jumpCost(b, c);
            if (cost < next[c]) {
              next[c] = cost;
              previous[placed][c] = static_cast<uint8_t>(b);
            }
          }
        }
        any = any || next[c] != UNREACHABLE;
      }
      if (!any) break;  // no room below: the rest has to start again further up
      for (uint16_t c = 0; c < CELLS; ++c) best[c] = next[c];
      ++placed;
    }
    if (placed == 0 && anyUsed) {  // every such letter is lit already
      ends_[count_ - 1] = true;
      for (bool& u : used) u = false;
      anyUsed = false;
      continue;
    }
    if (placed == 0) {  // not on the mask at all
      ++letters;
      --len;
      continue;
    }
    if (count_ + placed > MESSAGE_MAX_BYTES) return;

    uint16_t cell = 0;
    for (uint16_t c = 1; c < CELLS; ++c) {
      if (best[c] < best[cell]) cell = c;
    }
    for (uint8_t i = placed; i-- > 0;) {
      cells_[count_ + i] = static_cast<uint8_t>(cell);
      ends_[count_ + i] = (i == placed - 1) && (!together || placed == len);
      if (together) used[cell] = anyUsed = true;
      if (i > 0) cell = previous[i][cell];
    }
    count_ += placed;
    letters += placed;
    len -= placed;
  }
}
