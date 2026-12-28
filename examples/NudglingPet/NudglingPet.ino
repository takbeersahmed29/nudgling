// The complete pet. Settings are in config.h. SPDX-License-Identifier: MIT
#include "config.h"

nudgling::NudglingApp app;

void setup() {
  Serial.begin(115200);
  setCpuFrequencyMhz(80);  // plenty for 40 fps, and saves battery
  app.begin(nudglingConfig());
}

void loop() { app.loop(); }
