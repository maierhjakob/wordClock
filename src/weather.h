#pragma once

// Current temperature from Open-Meteo (no API key required).
// Returns false and leaves `tempC` untouched if the fetch or parse fails.
bool fetchTemperature(float latitude, float longitude, float& tempC);
