#pragma once

#include <FastLED.h>
#include <stdint.h>

#include "letter_text.h"

// Everything the settings page can change. Defaults come from config.h; the
// current values live in NVS flash, so they survive a reboot and a re-flash.
struct Settings {
  CRGB colorTime;
  CRGB colorMinutes;
  CRGB colorTimeNight;
  CRGB colorGreeting;
  CRGB colorDate;
  CRGB colorWarm;
  CRGB colorCold;
  CRGB colorTempMild;

  bool showGreeting;
  bool showDate;
  bool showWeather;      // WARM / KALT
  bool showTemperature;  // digits plus the C of NACHT
  bool showMinuteDots;

  uint8_t brightness;
  bool nightEnabled;
  uint8_t nightStartHour;
  uint8_t nightEndHour;
  uint8_t nightBrightness;
};

Settings defaultSettings();

// Falls back to the defaults when nothing is stored yet, or what is stored
// was written by a firmware with a different Settings layout.
void loadSettings(Settings& s);
void saveSettings(const Settings& s);

// Message::repeatMinutes: keep showing it until it is stopped.
constexpr uint16_t MESSAGE_FOREVER = 0xFFFF;

// The message from the settings page. Stored apart from Settings, so adding
// it did not invalidate the settings already in flash.
struct Message {
  char text[MESSAGE_MAX_BYTES + 1];  // UTF-8
  CRGB color;
  uint16_t repeatMinutes;  // 0 = only when asked, or MESSAGE_FOREVER
};

void loadMessage(Message& m);
void saveMessage(const Message& m);
