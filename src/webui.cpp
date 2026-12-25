#include "webui.h"

#include <ESPmDNS.h>
#include <WebServer.h>

#include "config.h"

// src/settings.html, embedded by board_build.embed_txtfiles in platformio.ini.
extern const char SETTINGS_PAGE[] asm("_binary_src_settings_html_start");
extern const char SETTINGS_PAGE_END[] asm("_binary_src_settings_html_end");

namespace {

WebServer server(80);
Settings* g_settings = nullptr;
Message* g_message = nullptr;
WebUiHooks g_hooks{};

// One table per field type, so the JSON out and the form fields in can never
// disagree on a name. The page uses the same keys.
struct ColorField {
  const char* key;
  CRGB Settings::*field;
};
struct BoolField {
  const char* key;
  bool Settings::*field;
};
struct ByteField {
  const char* key;
  uint8_t Settings::*field;
  uint8_t lo;
  uint8_t hi;
};

const ColorField COLOR_FIELDS[] = {
    {"time", &Settings::colorTime},
    {"minutes", &Settings::colorMinutes},
    {"timeNight", &Settings::colorTimeNight},
    {"greeting", &Settings::colorGreeting},
    {"date", &Settings::colorDate},
    {"warm", &Settings::colorWarm},
    {"cold", &Settings::colorCold},
    {"tempMild", &Settings::colorTempMild},
};

const BoolField BOOL_FIELDS[] = {
    {"showGreeting", &Settings::showGreeting},
    {"showDate", &Settings::showDate},
    {"showWeather", &Settings::showWeather},
    {"showTemperature", &Settings::showTemperature},
    {"showMinuteDots", &Settings::showMinuteDots},
    {"nightEnabled", &Settings::nightEnabled},
};

const ByteField BYTE_FIELDS[] = {
    {"brightness", &Settings::brightness, 1, 255},
    {"nightBrightness", &Settings::nightBrightness, 1, 255},
    {"nightStart", &Settings::nightStartHour, 0, 23},
    {"nightEnd", &Settings::nightEndHour, 0, 23},
};

// "#rrggbb" only -- exactly what <input type="color"> sends.
bool parseColor(const String& text, CRGB& out) {
  if (text.length() != 7 || text[0] != '#') {
    return false;
  }
  char* end = nullptr;
  const unsigned long v = strtoul(text.c_str() + 1, &end, 16);
  if (end != text.c_str() + 7) {
    return false;
  }
  out = CRGB((v >> 16) & 0xff, (v >> 8) & 0xff, v & 0xff);
  return true;
}

void appendKey(String& out, const char* key) {
  out += '"';
  out += key;
  out += "\":";
}

String settingsJson() {
  const Settings& s = *g_settings;
  String out = "{";
  for (const ColorField& f : COLOR_FIELDS) {
    const CRGB& c = s.*f.field;
    char hex[8];
    snprintf(hex, sizeof(hex), "#%02x%02x%02x", c.r, c.g, c.b);
    appendKey(out, f.key);
    out += '"';
    out += hex;
    out += "\",";
  }
  for (const BoolField& f : BOOL_FIELDS) {
    appendKey(out, f.key);
    out += (s.*f.field) ? "true," : "false,";
  }
  for (const ByteField& f : BYTE_FIELDS) {
    appendKey(out, f.key);
    out += static_cast<unsigned>(s.*f.field);
    out += ',';
  }

  const ClockStatus st = g_hooks.status();
  appendKey(out, "status");
  out += "{";
  appendKey(out, "temp");
  out += st.tempValid ? String(st.tempC, 1) : String("null");
  out += ',';
  appendKey(out, "night");
  out += st.night ? "true" : "false";
  out += ',';
  appendKey(out, "warmAbove");
  out += String(WEATHER_WARM_ABOVE_C, 0);
  out += ',';
  appendKey(out, "coldBelow");
  out += String(WEATHER_COLD_BELOW_C, 0);
  out += "}}";
  return out;
}

void sendJson() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", settingsJson());
}

void handlePage() {
  // embed_txtfiles appends a NUL, which the page itself does not include.
  const size_t len = SETTINGS_PAGE_END - SETTINGS_PAGE - 1;
  server.send_P(200, "text/html; charset=utf-8", SETTINGS_PAGE, len);
}

// Only the fields present in the form are changed. Everything is checked
// against a copy first, so one bad field leaves the clock untouched.
void handleUpdate() {
  Settings next = *g_settings;

  for (const ColorField& f : COLOR_FIELDS) {
    if (!server.hasArg(f.key)) continue;
    if (!parseColor(server.arg(f.key), next.*f.field)) {
      server.send(400, "text/plain", String("bad colour: ") + f.key);
      return;
    }
  }
  for (const BoolField& f : BOOL_FIELDS) {
    if (!server.hasArg(f.key)) continue;
    next.*f.field = server.arg(f.key) == "1";
  }
  for (const ByteField& f : BYTE_FIELDS) {
    if (!server.hasArg(f.key)) continue;
    const long v = server.arg(f.key).toInt();
    if (v < f.lo || v > f.hi) {
      server.send(400, "text/plain", String("out of range: ") + f.key);
      return;
    }
    next.*f.field = static_cast<uint8_t>(v);
  }

  *g_settings = next;
  saveSettings(next);
  g_hooks.onChange();
  sendJson();
}

void handleReset() {
  *g_settings = defaultSettings();
  saveSettings(*g_settings);
  g_hooks.onChange();
  Serial.println("[web] settings reset to defaults");
  sendJson();
}

void sendMessageJson() {
  char hex[8];
  const CRGB& c = g_message->color;
  snprintf(hex, sizeof(hex), "#%02x%02x%02x", c.r, c.g, c.b);

  String out = "{";
  appendKey(out, "text");
  out += '"';
  // Control characters never get this far, see handleMessage().
  for (const char* p = g_message->text; *p != '\0'; ++p) {
    if (*p == '"' || *p == '\\') out += '\\';
    out += *p;
  }
  out += "\",";
  appendKey(out, "color");
  out += '"';
  out += hex;
  out += "\",";
  appendKey(out, "repeat");
  // -1 stands for "until stopped", here and in handleMessage().
  out += g_message->repeatMinutes == MESSAGE_FOREVER ? -1 : static_cast<int>(g_message->repeatMinutes);
  out += '}';
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

// Saves the message and shows it right away.
void handleMessage() {
  Message next = *g_message;

  String text = server.arg("text");
  for (unsigned i = 0; i < text.length(); ++i) {
    if (static_cast<uint8_t>(text[i]) < ' ') text.setCharAt(i, ' ');
  }
  text.trim();
  if (text.isEmpty()) {
    server.send(400, "text/plain", "empty message");
    return;
  }
  if (text.length() > MESSAGE_MAX_BYTES) {
    server.send(400, "text/plain", "message too long");
    return;
  }
  static LetterText letters;
  letters.set(text.c_str());
  if (letters.count() == 0) {
    server.send(400, "text/plain", "nothing the mask can show");
    return;
  }
  strlcpy(next.text, text.c_str(), sizeof(next.text));

  if (server.hasArg("color") && !parseColor(server.arg("color"), next.color)) {
    server.send(400, "text/plain", "bad colour: color");
    return;
  }
  if (server.hasArg("repeat")) {
    const long v = server.arg("repeat").toInt();
    if (v < -1 || v > MESSAGE_REPEAT_MAX_MIN) {
      server.send(400, "text/plain", "out of range: repeat");
      return;
    }
    next.repeatMinutes = v == -1 ? MESSAGE_FOREVER : static_cast<uint16_t>(v);
  }

  *g_message = next;
  saveMessage(next);
  g_hooks.showMessage();
  sendMessageJson();
}

// Also ends the repetition, or the message would simply come back.
void handleMessageStop() {
  if (g_message->repeatMinutes != 0) {
    g_message->repeatMinutes = 0;
    saveMessage(*g_message);
  }
  g_hooks.stopMessage();
  sendMessageJson();
}

}  // namespace

void startWebUi(Settings& settings, Message& message, const WebUiHooks& hooks) {
  g_settings = &settings;
  g_message = &message;
  g_hooks = hooks;

  server.on("/", HTTP_GET, handlePage);
  server.on("/api/settings", HTTP_GET, sendJson);
  server.on("/api/settings", HTTP_POST, handleUpdate);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.on("/api/message", HTTP_GET, sendMessageJson);
  server.on("/api/message", HTTP_POST, handleMessage);
  server.on("/api/message/stop", HTTP_POST, handleMessageStop);
  server.onNotFound([] { server.send(404, "text/plain", "not found"); });
  server.begin();

  if (MDNS.begin(WEB_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[web] settings at http://%s.local\n", WEB_HOSTNAME);
  } else {
    Serial.println("[web] mDNS failed, use the IP address instead");
  }
}

void handleWebUi() {
  server.handleClient();
}
