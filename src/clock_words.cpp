#include "clock_words.h"

#include <math.h>

void RenderList::add(const Segment& seg, Category cat) {
  if (count_ >= MAX_RENDER_ITEMS || seg.len == 0) {
    return;
  }
  items_[count_].seg = seg;
  items_[count_].cat = cat;
  ++count_;
}

namespace {

// Pick the hour word. `hour24` is 0-23; ZWOELF covers both 0 and 12.
// At the full hour the clock reads "ein Uhr", not "eins Uhr".
Segment hourWord(int hour24, bool dropTrailingS) {
  int h12 = hour24 % 12;  // 0 means twelve
  if (h12 == 0) {
    return SEG_HOURS[11];  // ZWOELF
  }
  if (h12 == 1 && dropTrailingS) {
    return SEG_EIN;
  }
  return SEG_HOURS[h12 - 1];
}

// The grid holds UHR twice. Pick the one that follows the hour word when the
// panel is read top-left to bottom-right, so it never reads "UHR SIEBEN".
Segment uhrFor(const Segment& hour) {
  const uint8_t endCol = hour.col + hour.len;
  const bool upperWorks = (hour.row < SEG_UHR_UPPER.row) ||
                          (hour.row == SEG_UHR_UPPER.row && endCol <= SEG_UHR_UPPER.col);
  return upperWorks ? SEG_UHR_UPPER : SEG_UHR_LOWER;
}

bool sameSegment(const Segment& a, const Segment& b) {
  return a.row == b.row && a.col == b.col && a.len == b.len;
}

bool overlaps(const Segment& a, const Segment& b) {
  return a.row == b.row && a.col < b.col + b.len && b.col < a.col + a.len;
}

// Touching in the same row would read as one longer number.
bool touches(const Segment& a, const Segment& b) {
  return a.row == b.row && a.col <= b.col + b.len && b.col <= a.col + a.len;
}

}  // namespace

void buildTimeWords(int hour24, int minute, RenderList& out) {
  out.add(SEG_ES, Category::Time);
  out.add(SEG_IST, Category::Time);

  const int step = minute / 5;  // 0-11
  bool nextHour = false;

  switch (step) {
    case 0:
      break;
    case 1:  // five past
      out.add(SEG_MIN_FUENF, Category::Time);
      out.add(SEG_NACH, Category::Time);
      break;
    case 2:  // ten past
      out.add(SEG_MIN_ZEHN, Category::Time);
      out.add(SEG_NACH, Category::Time);
      break;
    case 3:  // quarter past -- UEBER is reserved for VIERTEL
      out.add(SEG_VIERTEL, Category::Time);
      out.add(SEG_UEBER, Category::Time);
      break;
    case 4:  // ten before half -- nearer to HALB than to the full hour
      out.add(SEG_MIN_ZEHN, Category::Time);
      out.add(SEG_VOR, Category::Time);
      out.add(SEG_HALB, Category::Time);
      nextHour = true;
      break;
    case 5:  // five before half
      out.add(SEG_MIN_FUENF, Category::Time);
      out.add(SEG_VOR, Category::Time);
      out.add(SEG_HALB, Category::Time);
      nextHour = true;
      break;
    case 6:  // half
      out.add(SEG_HALB, Category::Time);
      nextHour = true;
      break;
    case 7:  // five past half
      out.add(SEG_MIN_FUENF, Category::Time);
      out.add(SEG_NACH, Category::Time);
      out.add(SEG_HALB, Category::Time);
      nextHour = true;
      break;
    case 8:  // ten past half -- nearer to HALB than to the full hour
      out.add(SEG_MIN_ZEHN, Category::Time);
      out.add(SEG_NACH, Category::Time);
      out.add(SEG_HALB, Category::Time);
      nextHour = true;
      break;
    case 9:  // three quarters -- Austrian "dreiviertel vier" for 15:45
      out.add(SEG_DREIVIERTEL, Category::Time);
      nextHour = true;
      break;
    case 10:  // ten to
      out.add(SEG_MIN_ZEHN, Category::Time);
      out.add(SEG_VOR, Category::Time);
      nextHour = true;
      break;
    case 11:  // five to
      out.add(SEG_MIN_FUENF, Category::Time);
      out.add(SEG_VOR, Category::Time);
      nextHour = true;
      break;
    default:
      break;
  }

  const int shown = (hour24 + (nextHour ? 1 : 0)) % 24;
  const bool fullHour = (step == 0);

  const Segment hour = hourWord(shown, fullHour);
  out.add(hour, Category::Time);

  if (fullHour) {
    out.add(uhrFor(hour), Category::Time);
  }
}

void buildMinuteDots(int minute, RenderList& out) {
  const int dots = minute % 5;  // 0-4
  if (dots == 0) {
    return;
  }
  Segment seg = SEG_MINUTE_DOTS;
  seg.len = static_cast<uint8_t>(dots);
  out.add(seg, Category::MinuteDot);
}

void buildGreeting(int hour24, RenderList& out) {
  if (hour24 >= 5 && hour24 <= 10) {
    out.add(SEG_GUTEN, Category::Greeting);
    out.add(SEG_MORGEN, Category::Greeting);
  } else if (hour24 >= 11 && hour24 <= 16) {
    out.add(SEG_GUTEN, Category::Greeting);
    out.add(SEG_TAG, Category::Greeting);
  } else if (hour24 >= 17 && hour24 <= 22) {
    out.add(SEG_GUTEN, Category::Greeting);
    out.add(SEG_ABEND, Category::Greeting);
  } else {
    out.add(SEG_GUTE, Category::Greeting);  // GUTE NACHT drops the N
    out.add(SEG_NACHT, Category::Greeting);
  }
}

void buildDate(int day, int month, RenderList& out) {
  if (day >= 1 && day <= 31) {
    out.add(SEG_DAYS[day], Category::Date);
  }
  if (month >= 1 && month <= 12) {
    out.add(SEG_MONTHS[month - 1], Category::Date);
  }
}

void buildWeather(float tempC, float warmAboveC, float coldBelowC, RenderList& out) {
  if (tempC >= warmAboveC) {
    out.add(SEG_WARM, Category::Weather);
  } else if (tempC <= coldBelowC) {
    out.add(SEG_KALT, Category::Weather);
  }
}

int roundedDegrees(float tempC) {
  // floor(x + 0.5) rather than lroundf, to match Math.round in the preview.
  return static_cast<int>(floorf(tempC + 0.5f));
}

bool buildTemperature(float tempC, const Segment* avoid, RenderList& out) {
  const int rounded = roundedDegrees(tempC);
  const int value = rounded < 0 ? -rounded : rounded;
  if (value > MAX_NUMBER) {
    return false;
  }

  const Segment* fallback = nullptr;
  for (const NumberSpot& spot : NUMBER_SPOTS) {
    if (spot.value != value) {
      continue;
    }
    if (avoid != nullptr && overlaps(spot.seg, *avoid)) {
      continue;
    }
    if (avoid == nullptr || !touches(spot.seg, *avoid)) {
      out.add(spot.seg, Category::Temperature);
      return true;
    }
    if (fallback == nullptr) {
      fallback = &spot.seg;
    }
  }
  if (fallback == nullptr) {
    return false;
  }
  out.add(*fallback, Category::Temperature);
  return true;
}

void buildTempUnit(bool unitPhase, RenderList& out) {
  bool nachtLit = false;
  for (uint8_t i = 0; i < out.size(); ++i) {
    if (sameSegment(out[i].seg, SEG_NACHT)) {
      nachtLit = true;
    }
  }
  if (nachtLit && !unitPhase) {
    return;
  }
  out.add(SEG_TEMP_UNIT, Category::Temperature);
}
