#pragma once

#include <stdint.h>

#include "layout.h"

// What a lit segment means -- main.cpp maps this to a colour.
enum class Category : uint8_t {
  Time,
  MinuteDot,
  Greeting,
  Date,
  Weather,
  Temperature,
};

struct RenderItem {
  Segment seg;
  Category cat;
};

// Worst case is well under this: 6 time words + 4 dots + 2 greeting words
// + 2 date segments + 1 weather word + temperature number and unit.
constexpr uint8_t MAX_RENDER_ITEMS = 24;

class RenderList {
 public:
  void clear() { count_ = 0; }
  void add(const Segment& seg, Category cat);

  uint8_t size() const { return count_; }
  const RenderItem& operator[](uint8_t i) const { return items_[i]; }

 private:
  RenderItem items_[MAX_RENDER_ITEMS];
  uint8_t count_ = 0;
};

// ES IST ... UHR, in Austrian dialect: "viertel ueber zehn", "dreiviertel vier".
// `hour24` is 0-23, `minute` 0-59.
void buildTimeWords(int hour24, int minute, RenderList& out);

// 1-4 dots for the minutes past the displayed five-minute step.
void buildMinuteDots(int minute, RenderList& out);

// GUTEN MORGEN / GUTEN TAG / GUTEN ABEND / GUTE NACHT.
void buildGreeting(int hour24, RenderList& out);

// Day as adjacent digits plus the month abbreviation. `month` is 1-12.
void buildDate(int day, int month, RenderList& out);

// WARM above the upper threshold, KALT below the lower one, nothing between.
void buildWeather(float tempC, float warmAboveC, float coldBelowC, RenderList& out);

// Whole degrees, spelled with the grid's digits. There is no minus sign, so
// frost shows its magnitude (main.cpp colours it blue, like KALT). Picks a spot clear of
// `avoid` -- the day-of-month digits, or nullptr. Returns false when nothing
// was lit: above MAX_NUMBER, or the only spot is the day itself.
bool buildTemperature(float tempC, const Segment* avoid, RenderList& out);

// The C of NACHT as the unit. While GUTE NACHT is lit the cell belongs to
// both, so it takes turns: `unitPhase` false hands it back to the greeting.
// Call after buildGreeting.
void buildTempUnit(bool unitPhase, RenderList& out);

// Rounded the way the readout shows it, so -0.3 counts as 0, not frost.
int roundedDegrees(float tempC);
