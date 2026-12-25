#pragma once

#include <stdint.h>

#include "layout.h"

// Longest message in UTF-8 bytes, without the terminating NUL.
constexpr uint16_t MESSAGE_MAX_BYTES = 300;

// Spells a message with the letters printed on the mask. Every word becomes
// one picture (a very long one several), with its letters in reading order --
// top-left to bottom-right, side by side -- as far as the grid allows it.
// No Arduino dependencies: the simulator prints the same pictures.
class LetterText {
 public:
  // Case does not matter. ß becomes SS; the mask has no Q and no Y, so K and
  // I stand in. Punctuation and emojis are left out.
  void set(const char* utf8);

  // Letters to light, one after the other. 0 = nothing the mask can show.
  uint16_t count() const { return count_; }
  uint8_t row(uint16_t i) const { return cells_[i] / GRID_SIZE; }
  uint8_t col(uint16_t i) const { return cells_[i] % GRID_SIZE; }

  // The picture is complete with this letter; the next one starts afresh.
  bool endsPicture(uint16_t i) const { return ends_[i]; }

 private:
  void addWord(const uint32_t* letters, uint16_t len);

  uint8_t cells_[MESSAGE_MAX_BYTES];
  bool ends_[MESSAGE_MAX_BYTES];
  uint16_t count_ = 0;
};
