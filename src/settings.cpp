#include "settings.h"

#include <Preferences.h>

#include "config.h"

namespace {

constexpr char NVS_NAMESPACE[] = "wortuhr";
constexpr char NVS_KEY[] = "settings";

// Bump whenever the meaning of a Settings field changes without its size
// changing, so old flash contents are dropped instead of misread.
constexpr uint8_t SETTINGS_VERSION = 1;

constexpr char NVS_MESSAGE_KEY[] = "message";
constexpr uint8_t MESSAGE_VERSION = 1;

struct StoredMessage {
  uint8_t version;
  Message message;
};

struct Stored {
  uint8_t version;
  Settings settings;
};

}  // namespace

Settings defaultSettings() {
  Settings s{};
  s.colorTime = COLOR_TIME;
  s.colorMinutes = COLOR_MINUTES;
  s.colorTimeNight = COLOR_TIME_NIGHT;
  s.colorGreeting = COLOR_GREETING;
  s.colorDate = COLOR_DATE;
  s.colorWarm = COLOR_WARM;
  s.colorCold = COLOR_COLD;
  s.colorTempMild = COLOR_TEMP_MILD;

  s.showGreeting = SHOW_GREETING;
  s.showDate = SHOW_DATE;
  s.showWeather = true;
  s.showTemperature = SHOW_TEMPERATURE;
  s.showMinuteDots = true;

  s.brightness = LED_BRIGHTNESS;
  s.nightEnabled = NIGHT_ENABLED;
  s.nightStartHour = NIGHT_START_HOUR;
  s.nightEndHour = NIGHT_END_HOUR;
  s.nightBrightness = NIGHT_BRIGHTNESS;
  return s;
}

void loadSettings(Settings& s) {
  s = defaultSettings();

  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) {
    Serial.println("[settings] nothing stored, using defaults");
    return;
  }
  Stored stored{};
  const bool ok = prefs.getBytesLength(NVS_KEY) == sizeof(stored) &&
                  prefs.getBytes(NVS_KEY, &stored, sizeof(stored)) == sizeof(stored) &&
                  stored.version == SETTINGS_VERSION;
  prefs.end();

  if (ok) {
    s = stored.settings;
    Serial.println("[settings] loaded from flash");
  } else {
    Serial.println("[settings] nothing usable stored, using defaults");
  }
}

void saveSettings(const Settings& s) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    Serial.println("[settings] could not open flash");
    return;
  }
  const Stored stored{SETTINGS_VERSION, s};
  prefs.putBytes(NVS_KEY, &stored, sizeof(stored));
  prefs.end();
}

void loadMessage(Message& m) {
  m = Message{};
  m.color = COLOR_MESSAGE;

  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) {
    return;
  }
  StoredMessage stored{};
  if (prefs.getBytesLength(NVS_MESSAGE_KEY) == sizeof(stored) &&
      prefs.getBytes(NVS_MESSAGE_KEY, &stored, sizeof(stored)) == sizeof(stored) &&
      stored.version == MESSAGE_VERSION) {
    m = stored.message;
    m.text[MESSAGE_MAX_BYTES] = '\0';
  }
  prefs.end();
}

void saveMessage(const Message& m) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    Serial.println("[settings] could not open flash");
    return;
  }
  const StoredMessage stored{MESSAGE_VERSION, m};
  prefs.putBytes(NVS_MESSAGE_KEY, &stored, sizeof(stored));
  prefs.end();
}
