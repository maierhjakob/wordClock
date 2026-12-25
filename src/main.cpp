#include <Arduino.h>
#include <FastLED.h>
#include <WiFi.h>
#include <time.h>

#include "clock_words.h"
#include "config.h"
#include "layout.h"
#include "letter_text.h"
#include "mapping.h"
#include "secrets.h"
#include "settings.h"
#include "weather.h"
#include "webui.h"

namespace {

CRGB leds[NUM_LEDS];

float g_tempC = 0.0f;
bool g_tempValid = false;
unsigned long g_lastWeatherMs = 0;     // last fetch attempt
unsigned long g_lastWeatherOkMs = 0;   // last successful fetch
bool g_lastWeatherFailed = false;
unsigned long g_lastWifiRetryMs = 0;
int g_lastRenderedMinute = -1;
int g_lastRenderedPhase = -1;
bool g_night = false;
Settings g_settings;

Message g_message;
LetterText g_letters;
bool g_messagePlaying = false;
uint8_t g_messagePass = 0;
uint16_t g_messageNext = 0;           // next letter to light
bool g_messageClear = false;          // go dark before that letter
unsigned long g_messageStepMs = 0;    // when the last step was drawn
unsigned long g_messageWaitMs = 0;    // how long it stays
unsigned long g_messageLastMs = 0;    // when the message last ended (or boot)

// ---------------------------------------------------------------- painting

CRGB colorFor(Category cat) {
  switch (cat) {
    case Category::Time:
      return g_night ? g_settings.colorTimeNight : g_settings.colorTime;
    case Category::MinuteDot: {
      CRGB c = g_night ? g_settings.colorTimeNight : g_settings.colorMinutes;
      return c.nscale8(MINUTE_DOTS_SCALE);
    }
    case Category::Greeting:  return g_settings.colorGreeting;
    case Category::Date:      return g_settings.colorDate;
    case Category::Weather:
      return g_tempC >= WEATHER_WARM_ABOVE_C ? g_settings.colorWarm : g_settings.colorCold;
    case Category::Temperature:
      if (g_tempC >= WEATHER_WARM_ABOVE_C) return g_settings.colorWarm;
      if (roundedDegrees(g_tempC) < 0) return g_settings.colorCold;
      return g_settings.colorTempMild;
  }
  return CRGB::White;
}

void paint(const Segment& seg, const CRGB& color) {
  for (uint8_t i = 0; i < seg.len; ++i) {
    const uint16_t idx = xyToIndex(seg.row, seg.col + i);
    if (idx != NO_LED && idx < NUM_LEDS) {
      leds[idx] = color;
    }
  }
}

bool isNight(int hour24) {
  if (!g_settings.nightEnabled) {
    return false;
  }
  const int start = g_settings.nightStartHour;
  const int end = g_settings.nightEndHour;
  if (start > end) {  // spans midnight
    return hour24 >= start || hour24 < end;
  }
  return hour24 >= start && hour24 < end;
}

// Day or night: sets g_night and dims the panel to match.
void applyNightMode(int hour24) {
  g_night = isNight(hour24);
  FastLED.setBrightness(g_night ? g_settings.nightBrightness : g_settings.brightness);
  FastLED.setTemperature(g_night ? NIGHT_TEMPERATURE : UncorrectedTemperature);
}

void paint(const RenderList& list) {
  for (uint8_t i = 0; i < list.size(); ++i) {
    paint(list[i].seg, colorFor(list[i].cat));
  }
}

// ---------------------------------------------------------------- network

void connectWifi() {
  Serial.printf("[wifi] connecting to %s", WIFI_SSID);
  WiFi.setHostname(WEB_HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const unsigned long deadline = millis() + 30000;
  while (WiFi.status() != WL_CONNECTED && millis() < deadline) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[wifi] connected, ip %s\n", WiFi.localIP().toString().c_str());
  } else {
    // Not fatal: the clock keeps running on its internal time and simply
    // shows nothing for the weather until the next reconnect attempt.
    Serial.println("[wifi] failed, continuing without network");
  }
}

void syncTime() {
  configTzTime(TIMEZONE, NTP_SERVER_1, NTP_SERVER_2);

  Serial.print("[ntp] waiting for time");
  struct tm t{};
  const unsigned long deadline = millis() + 20000;
  while (millis() < deadline) {
    if (getLocalTime(&t, 500) && t.tm_year > 120) {  // year > 2020
      Serial.printf("\n[ntp] %04d-%02d-%02d %02d:%02d:%02d\n",
                    t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                    t.tm_hour, t.tm_min, t.tm_sec);
      return;
    }
    Serial.print('.');
  }
  Serial.println("\n[ntp] no time yet, will retry in the background");
}

// Auto-reconnect does not always recover (e.g. after the router reboots),
// so nudge the driver ourselves while the link is down.
void maintainWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }
  const unsigned long now = millis();
  if (now - g_lastWifiRetryMs < 30000UL) {
    return;
  }
  g_lastWifiRetryMs = now;
  Serial.println("[wifi] disconnected, reconnecting");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void refreshWeather(bool force) {
  if (!WEATHER_ENABLED) {
    return;
  }
  const unsigned long now = millis();
  const unsigned long interval = g_lastWeatherFailed ? WEATHER_RETRY_MS : WEATHER_REFRESH_MS;
  if (!force && (now - g_lastWeatherMs) < interval) {
    return;
  }
  g_lastWeatherMs = now;

  float t = 0.0f;
  if (fetchTemperature(WEATHER_LATITUDE, WEATHER_LONGITUDE, t)) {
    g_tempC = t;
    g_tempValid = true;
    g_lastWeatherOkMs = now;
    g_lastWeatherFailed = false;
    g_lastRenderedMinute = -1;  // show the new value right away
    Serial.printf("[weather] %.1f C\n", t);
    return;
  }

  g_lastWeatherFailed = true;
  // g_lastWeatherOkMs is 0 until the first success, so this also counts
  // from boot when the clock never got a reading at all.
  if (now - g_lastWeatherOkMs > WEATHER_REBOOT_MS) {
    Serial.println("[weather] no reading for too long, rebooting");
    Serial.flush();
    ESP.restart();
  }
}

// ---------------------------------------------------------------- message

void startMessage() {
  if (g_message.text[0] == '\0') {
    return;
  }
  g_letters.set(g_message.text);
  if (g_letters.count() == 0) {
    return;
  }
  Serial.printf("[message] %s\n", g_message.text);
  g_messagePass = 0;
  g_messageNext = 0;
  g_messageClear = true;  // take the clock off the panel first
  g_messageWaitMs = 0;
  g_messagePlaying = true;
}

void stopMessage() {
  if (!g_messagePlaying) {
    return;
  }
  g_messagePlaying = false;
  g_messageLastMs = millis();
  g_lastRenderedMinute = -1;  // bring the clock back right away
}

// Starts a due repetition. Repetitions pause at night; "Anzeigen" on the
// settings page works at any hour, and so does a permanent message.
void repeatMessage() {
  if (!g_messagePlaying && g_message.repeatMinutes == MESSAGE_FOREVER) {
    startMessage();  // after a reboot
    return;
  }
  if (g_messagePlaying || g_message.repeatMinutes == 0 || g_night) {
    return;
  }
  if (millis() - g_messageLastMs >= g_message.repeatMinutes * 60000UL) {
    startMessage();
  }
}

void renderMessage() {
  const unsigned long now = millis();
  if (now - g_messageStepMs < g_messageWaitMs) {
    return;
  }
  g_messageStepMs = now;

  if (g_messageClear) {
    g_messageClear = false;
    if (g_messageNext >= g_letters.count()) {
      g_messageNext = 0;
      if (g_message.repeatMinutes != MESSAGE_FOREVER && ++g_messagePass >= MESSAGE_PASSES) {
        stopMessage();
        return;
      }
    }
    // A permanent message keeps renderClock() from running for days, so the
    // night dimming has to be followed here as well.
    struct tm t{};
    if (getLocalTime(&t, 0)) {
      applyNightMode(t.tm_hour);
    }
    FastLED.clear();
    FastLED.show();
    if (g_messageNext == 0) {
      refreshWeather(false);  // may block; nobody notices while it is dark
      g_messageStepMs = millis();
    }
    g_messageWaitMs = MESSAGE_GAP_MS;
    return;
  }

  const uint16_t idx = xyToIndex(g_letters.row(g_messageNext), g_letters.col(g_messageNext));
  if (idx < NUM_LEDS) {
    leds[idx] = g_message.color;
  }
  FastLED.show();
  g_messageClear = g_letters.endsPicture(g_messageNext);
  g_messageWaitMs = g_messageClear ? MESSAGE_WORD_MS : MESSAGE_LETTER_MS;
  ++g_messageNext;
}

// ---------------------------------------------------------------- web

// Redraw on the next loop instead of waiting for the minute to change.
void onSettingsChanged() {
  g_lastRenderedMinute = -1;
}

ClockStatus clockStatus() {
  return {g_tempValid, g_tempC, g_night};
}

// ---------------------------------------------------------------- modes

void renderClock() {
  struct tm t{};
  if (!getLocalTime(&t, 100)) {
    return;
  }
  // The shared C of NACHT swaps between greeting and unit every 5 s, so
  // redraw on that beat as well as on the minute.
  const int phase = (t.tm_sec / 5) % 2;
  if (t.tm_min == g_lastRenderedMinute && phase == g_lastRenderedPhase) {
    return;
  }
  const bool newMinute = (t.tm_min != g_lastRenderedMinute);
  g_lastRenderedMinute = t.tm_min;
  g_lastRenderedPhase = phase;

  RenderList list;
  buildTimeWords(t.tm_hour, t.tm_min, list);
  if (g_settings.showMinuteDots) {
    buildMinuteDots(t.tm_min, list);
  }
  if (g_settings.showGreeting) {
    buildGreeting(t.tm_hour, list);
  }
  if (g_settings.showDate) {
    buildDate(t.tm_mday, t.tm_mon + 1, list);
  }
  if (g_tempValid) {
    if (g_settings.showWeather) {
      buildWeather(g_tempC, WEATHER_WARM_ABOVE_C, WEATHER_COLD_BELOW_C, list);
    }
    if (g_settings.showTemperature) {
      const Segment* dayDigits = g_settings.showDate ? &SEG_DAYS[t.tm_mday] : nullptr;
      if (buildTemperature(g_tempC, dayDigits, list)) {
        buildTempUnit(phase == 0, list);
      }
    }
  }

  applyNightMode(t.tm_hour);

  FastLED.clear();
  paint(list);
  FastLED.show();

  if (newMinute) {
    Serial.printf("[clock] %02d:%02d -> %u segments%s\n", t.tm_hour, t.tm_min,
                  static_cast<unsigned>(list.size()), g_night ? " (night)" : "");
  }
}

// Light LED 0 alone. Whichever corner glows is the strip's origin. It cycles
// red, green, blue, white: an LED that follows the cycle is receiving data,
// and if red shows as green the panel wants a different color order.
void testFirstLed() {
  const CRGB colors[] = {CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::White};
  const char* names[] = {"red", "green", "blue", "white"};
  for (uint8_t i = 0; i < 4; ++i) {
    FastLED.clear();
    leds[0] = colors[i];
    FastLED.show();
    Serial.printf("[test] LED 0 %s\n", names[i]);
    delay(1500);
  }
}

// Walk the first 16 LEDs. Watch which way they travel and whether they wrap
// to the next line forwards (no serpentine) or backwards (serpentine).
void testOrientation() {
  for (int i = 0; i < 32; ++i) {
    FastLED.clear();
    leds[i] = (i < GRID_SIZE) ? CRGB::Red : CRGB::Green;
    FastLED.show();
    delay(400);
  }
}

// Draw logical row 0 red and column 0 green using the configured flags.
// Correct settings put the red line along the top and green down the left,
// meeting in the top-left corner (yellow).
void testMapping() {
  FastLED.clear();
  for (uint8_t i = 0; i < GRID_SIZE; ++i) {
    const uint16_t top = xyToIndex(0, i);
    const uint16_t left = xyToIndex(i, 0);
    if (top != NO_LED) leds[top] = CRGB::Red;
    if (left != NO_LED) leds[left] += CRGB::Green;
  }
  FastLED.show();
  delay(1000);
}

// Cycle through every defined word so you can check the mask alignment.
void testAllWords() {
  struct Named {
    const char* name;
    Segment seg;
  };
  const Named words[] = {
      {"ES", SEG_ES}, {"IST", SEG_IST}, {"FUENF (min)", SEG_MIN_FUENF},
      {"ZEHN (min)", SEG_MIN_ZEHN}, {"ZWANZIG", SEG_MIN_ZWANZIG},
      {"VIERTEL", SEG_VIERTEL}, {"DREIVIERTEL", SEG_DREIVIERTEL},
      {"HALB", SEG_HALB}, {"VOR", SEG_VOR}, {"UEBER", SEG_UEBER},
      {"NACH", SEG_NACH}, {"UHR (Z7)", SEG_UHR_UPPER},
      {"UHR (Z15)", SEG_UHR_LOWER}, {"EIN", SEG_EIN},
      {"GUTEN", SEG_GUTEN}, {"GUTE", SEG_GUTE}, {"MORGEN", SEG_MORGEN},
      {"TAG", SEG_TAG}, {"ABEND", SEG_ABEND}, {"NACHT", SEG_NACHT},
      {"WARM", SEG_WARM}, {"KALT", SEG_KALT}, {"MINUTE DOTS", SEG_MINUTE_DOTS},
      {"C (unit)", SEG_TEMP_UNIT},
  };

  for (const Named& w : words) {
    FastLED.clear();
    paint(w.seg, COLOR_TIME);
    FastLED.show();
    Serial.printf("[test] %s\n", w.name);
    delay(700);
  }
  for (uint8_t h = 0; h < 12; ++h) {
    FastLED.clear();
    paint(SEG_HOURS[h], COLOR_TIME);
    FastLED.show();
    Serial.printf("[test] hour %u\n", static_cast<unsigned>(h + 1));
    delay(700);
  }
  for (uint8_t m = 0; m < 12; ++m) {
    FastLED.clear();
    paint(SEG_MONTHS[m], COLOR_DATE);
    FastLED.show();
    Serial.printf("[test] month %u\n", static_cast<unsigned>(m + 1));
    delay(700);
  }
  for (uint8_t d = 1; d <= 31; ++d) {
    FastLED.clear();
    paint(SEG_DAYS[d], COLOR_DATE);
    FastLED.show();
    Serial.printf("[test] day %u\n", static_cast<unsigned>(d));
    delay(500);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== Wortuhr ===");

  loadSettings(g_settings);
  loadMessage(g_message);

  FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(g_settings.brightness);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, LED_MAX_MILLIAMPS);
  FastLED.clear(true);

  if (RUN_MODE == RunMode::Clock) {
    connectWifi();
    syncTime();
    refreshWeather(true);
    startWebUi(g_settings, g_message,
               {onSettingsChanged, clockStatus, startMessage, stopMessage});
  } else {
    Serial.println("[mode] test mode -- set RUN_MODE to Clock in config.h "
                   "once the orientation flags are right");
  }
}

void loop() {
  switch (RUN_MODE) {
    case RunMode::Clock:
      // renderClock() only redraws when something changed, so a short
      // delay keeps the settings page responsive at no cost to the panel.
      handleWebUi();
      repeatMessage();
      if (g_messagePlaying) {
        renderMessage();
      } else {
        renderClock();
        // Blocks while it fetches; renderMessage() finds its own moment.
        refreshWeather(false);
      }
      maintainWifi();
      delay(10);
      break;
    case RunMode::TestFirstLed:
      testFirstLed();
      break;
    case RunMode::TestOrientation:
      testOrientation();
      break;
    case RunMode::TestMapping:
      testMapping();
      break;
    case RunMode::TestAllWords:
      testAllWords();
      break;
  }
}
