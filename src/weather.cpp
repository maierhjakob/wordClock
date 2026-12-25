#include "weather.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

// The response is small and predictable:
//   {...,"current_units":{...,"temperature_2m":"°C"},
//    "current":{"time":"...","interval":900,"temperature_2m":12.3}}
// so a targeted scan beats pulling in a JSON library. The key appears twice;
// only the one inside "current" holds the value.
bool parseTemperature(const String& body, float& tempC) {
  const int current = body.indexOf("\"current\":");
  if (current < 0) {
    return false;
  }
  const char* key = "\"temperature_2m\":";
  const int at = body.indexOf(key, current);
  if (at < 0) {
    return false;
  }
  const char* start = body.c_str() + at + strlen(key);
  char* end = nullptr;
  const float value = strtof(start, &end);
  if (end == start) {
    return false;
  }
  tempC = value;
  return true;
}

}  // namespace

bool fetchTemperature(float latitude, float longitude, float& tempC) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[weather] skipped, wifi not connected");
    return false;
  }

  char url[160];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast"
           "?latitude=%.4f&longitude=%.4f&current=temperature_2m",
           latitude, longitude);

  WiFiClientSecure client;
  // Open-Meteo is a public read-only endpoint and the payload steers nothing
  // but a WARM/KALT pixel, so skipping certificate pinning is acceptable here.
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(client, url)) {
    Serial.println("[weather] could not start request");
    return false;
  }

  const int status = http.GET();
  if (status != HTTP_CODE_OK) {
    Serial.printf("[weather] HTTP %d %s\n", status, http.errorToString(status).c_str());
    http.end();
    return false;
  }

  const String body = http.getString();
  http.end();

  if (!parseTemperature(body, tempC)) {
    Serial.println("[weather] could not parse temperature");
    return false;
  }
  return true;
}
