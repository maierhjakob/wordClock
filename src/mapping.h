#pragma once

#include <stdint.h>

#include "layout.h"

// Translate a logical grid position -- row 0 = top, col 0 = left, matching
// the printed mask -- into the strip index the panel actually uses.
// Out-of-range positions return NO_LED so callers can skip them safely.
constexpr uint16_t NO_LED = 0xFFFF;

uint16_t xyToIndex(uint8_t row, uint8_t col);
