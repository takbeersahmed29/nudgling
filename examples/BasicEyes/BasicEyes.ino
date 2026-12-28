// Just the eyes: ESP32-C3 + OLED, no sensor needed. Steps through every expression.
// Wiring: OLED SDA -> GPIO6, SCL -> GPIO7, VCC -> 3V3, GND -> G.
// SPDX-License-Identifier: MIT
#include <Nudgling.h>
using namespace nudgling;

OledDisplay oled;
EyeAnimator eyes;
Canvas canvas;
RateGate frame(25), change(2500);
int current = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(6, 7, 400000);
  while (!oled.begin()) {
    Serial.println("No display found. Check the four OLED wires.");
    delay(1000);
  }
}

void loop() {
  const uint32_t now = millis();
  if (change.due(now)) {
    const Expression& e = *expressions::kAll[current];
    current = (current + 1) % expressions::kCount;
    eyes.setExpression(e);
    Serial.println(e.name);
  }
  if (frame.due(now)) {
    eyes.update(now);
    canvas.clear();
    eyes.draw(canvas);
    oled.show(canvas);
  }
}
