#pragma once

#include <stdint.h>

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------

// Data line to the panel's DIN pad. Keep the 330-470 ohm series resistor.
constexpr int LED_DATA_PIN = 4;  // GPIO 5 on this board reads stuck high

constexpr int NUM_LEDS = 256;  // 16 x 16

// The project runs the matrix off the ESP32's 5V pin, which only works
// because a word clock never lights many LEDs at once. Do not raise this
// without feeding 5V into the panel directly.
//
// Measured against the real word logic, the worst case is 47 of 256 cells
// lit (06:39, "FUENF NACH HALB SIEBEN" + 4 dots + greeting + date + WARM),
// before the temperature readout added up to 3 more:
//   brightness 255 -> ~2180 mA      brightness 60 -> ~670 mA
// Of that, ~205 mA is the driver ICs' idle draw, which no amount of dimming
// removes -- every WS2812B pulls ~0.8 mA just being powered.
constexpr uint8_t LED_BRIGHTNESS = 60;  // 0-255, ~24%

// Hard ceiling, independent of the estimate above: FastLED scales brightness
// down on its own if a frame would exceed this. The current flows through the
// ESP32 board's USB connector and protection diode, and some dev kits fuse
// that path at 500 mA -- lower this to 450 if yours is one of them.
constexpr uint32_t LED_MAX_MILLIAMPS = 800;

// ---------------------------------------------------------------------------
// Panel orientation
// ---------------------------------------------------------------------------
// WS2812 panels differ in where LED 0 sits and how the rows snake. Run
// RunMode::TestOrientation once, read the notes it prints over serial, then
// set these four flags. Everything else is orientation-independent.

// LED 0 is on the right-hand side of its row.
constexpr bool MATRIX_FLIP_X = true;
// LED 0 is in the bottom row.
constexpr bool MATRIX_FLIP_Y = false;
// The strip runs down columns instead of along rows.
constexpr bool MATRIX_COLUMN_MAJOR = false;
// Rows (or columns) alternate direction -- the usual zig-zag wiring.
constexpr bool MATRIX_SERPENTINE = true;

// ---------------------------------------------------------------------------
// Run mode
// ---------------------------------------------------------------------------

enum class RunMode : uint8_t {
  Clock,            // normal operation
  TestFirstLed,     // light LED 0 only -- find the origin corner
  TestOrientation,  // walk LED 0..15 -- find the wiring direction
  TestMapping,      // draw row 0 and column 0 -- confirm the flags above
  TestAllWords,     // cycle through every word -- proof the mask lines up
};

constexpr RunMode RUN_MODE = RunMode::Clock;

// ---------------------------------------------------------------------------
// Colours (GRB panels; FastLED handles the channel order)
// ---------------------------------------------------------------------------
// These, the night-mode values and the Display switches below are only the
// defaults: the settings page can change them, and its values are kept in
// flash across re-flashing. "Zurücksetzen" there brings these back.

#define COLOR_TIME      CRGB(255, 255, 255)  // white
#define COLOR_MINUTES   CRGB(255, 255, 255)
// The minute dots are dimmed to this fraction of their colour, day and night,
// so they sit behind the words. 0-255, 255 = as bright as the time.
constexpr uint8_t MINUTE_DOTS_SCALE = 153;  // ~60%
#define COLOR_GREETING  CRGB(120, 255, 140)  // green
#define COLOR_DATE      CRGB(255,  20,  20)  // red
#define COLOR_WARM      CRGB(255, 110,   0)  // orange
#define COLOR_COLD      CRGB( 20,  40, 200)  // dark blue
// The temperature digits take COLOR_WARM whenever WARM is lit, COLOR_COLD only
// below zero (there is no minus sign), and this colour in between.
#define COLOR_TEMP_MILD CRGB(100, 150,  20)  // mossy green

// ---------------------------------------------------------------------------
// Night mode
// ---------------------------------------------------------------------------
// From NIGHT_START_HOUR until NIGHT_END_HOUR the panel dims and shifts every
// colour towards warm light. Blue suffers most from the shift, so KALT and
// frost digits get noticeably darker at night.

constexpr bool NIGHT_ENABLED = true;
constexpr int NIGHT_START_HOUR = 20;  // 20:00
constexpr int NIGHT_END_HOUR = 8;     // until 07:59
constexpr uint8_t NIGHT_BRIGHTNESS = LED_BRIGHTNESS / 5;  // 20% of the day level

// FastLED colour temperature applied on top of the colours above. Warmer:
// Tungsten40W (2600 K) -> Candle (1900 K). UncorrectedTemperature turns it off.
#define NIGHT_TEMPERATURE Tungsten40W

// Time words and minute dots at night, instead of white. NIGHT_TEMPERATURE
// still applies on top, so this ends up a shade more orange on the panel.
#define COLOR_TIME_NIGHT CRGB(255, 170,  40)  // warm yellow-orange

// ---------------------------------------------------------------------------
// Time
// ---------------------------------------------------------------------------

// Europe/Vienna, including the DST switch-over rules.
constexpr char TIMEZONE[] = "CET-1CEST,M3.5.0,M10.5.0/3";
constexpr char NTP_SERVER_1[] = "at.pool.ntp.org";
constexpr char NTP_SERVER_2[] = "pool.ntp.org";

// ---------------------------------------------------------------------------
// Weather
// ---------------------------------------------------------------------------

constexpr bool WEATHER_ENABLED = true;

// Open-Meteo needs no API key. Default coordinates: Graz.
constexpr float WEATHER_LATITUDE = 47.0707f;
constexpr float WEATHER_LONGITUDE = 15.4395f;

constexpr float WEATHER_WARM_ABOVE_C = 20.0f;
constexpr float WEATHER_COLD_BELOW_C = 5.0f;

constexpr unsigned long WEATHER_REFRESH_MS = 15UL * 60UL * 1000UL;  // 15 min
// After a failed fetch, try again sooner than the regular refresh.
constexpr unsigned long WEATHER_RETRY_MS = 60UL * 1000UL;  // 1 min
// Watchdog: reboot if no fetch has succeeded for this long. Clears a lost
// WiFi link or a starved TLS stack; the time comes back from NTP on boot.
constexpr unsigned long WEATHER_REBOOT_MS = 60UL * 60UL * 1000UL;  // 1 h

// ---------------------------------------------------------------------------
// Display
// ---------------------------------------------------------------------------

constexpr bool SHOW_DATE = true;
constexpr bool SHOW_GREETING = true;
// Degrees on the digits plus the C of NACHT; needs WEATHER_ENABLED.
constexpr bool SHOW_TEMPERATURE = true;

// ---------------------------------------------------------------------------
// Messages
// ---------------------------------------------------------------------------
// Text typed on the settings page is spelled word by word with the letters of
// the mask, which light up one after the other.

#define COLOR_MESSAGE COLOR_WARM
constexpr unsigned long MESSAGE_LETTER_MS = 350;  // from one letter to the next
constexpr unsigned long MESSAGE_WORD_MS = 1500;   // the finished word stays lit
constexpr unsigned long MESSAGE_GAP_MS = 400;     // dark before the next word
constexpr uint8_t MESSAGE_PASSES = 2;             // times the message is shown
constexpr uint16_t MESSAGE_REPEAT_MAX_MIN = 24 * 60;

// ---------------------------------------------------------------------------
// Settings page
// ---------------------------------------------------------------------------

// Open http://wortuhr.local from any device on the same Wi-Fi.
constexpr char WEB_HOSTNAME[] = "wortuhr";
