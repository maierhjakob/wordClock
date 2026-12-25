#include "mapping.h"

#include "config.h"

uint16_t xyToIndex(uint8_t row, uint8_t col) {
  if (row >= GRID_SIZE || col >= GRID_SIZE) {
    return NO_LED;
  }

  uint8_t r = MATRIX_FLIP_Y ? (GRID_SIZE - 1 - row) : row;
  uint8_t c = MATRIX_FLIP_X ? (GRID_SIZE - 1 - col) : col;

  // Along the strip, `major` counts the lines and `minor` walks within one.
  uint8_t major = MATRIX_COLUMN_MAJOR ? c : r;
  uint8_t minor = MATRIX_COLUMN_MAJOR ? r : c;

  if (MATRIX_SERPENTINE && (major & 1)) {
    minor = GRID_SIZE - 1 - minor;
  }

  return static_cast<uint16_t>(major) * GRID_SIZE + minor;
}
