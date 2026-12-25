#pragma once

#include "settings.h"

// What the settings page shows above the controls.
struct ClockStatus {
  bool tempValid;
  float tempC;
  bool night;
};

struct WebUiHooks {
  void (*onChange)();          // settings were changed and saved
  ClockStatus (*status)();
  void (*showMessage)();       // the message was changed and saved; show it
  void (*stopMessage)();
};

// Serves the settings page on port 80, reachable as http://<WEB_HOSTNAME>.local.
// `settings` and `message` are edited in place.
void startWebUi(Settings& settings, Message& message, const WebUiHooks& hooks);

// Call often from loop().
void handleWebUi();
