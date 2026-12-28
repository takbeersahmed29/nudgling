// Uses the eye engine with the Adafruit SSD1306 library instead of the built-in driver.
// The canvas has the same memory layout as Adafruit's buffer, so one memcpy is enough.
// Needs the "Adafruit SSD1306" and "Adafruit GFX Library" libraries.
// SPDX-License-Identifier: MIT
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <NudglingCore.h>  // only the hardware-free part
#include <Wire.h>
using namespace nudgling;

Adafruit_SSD1306 display(128, 64, &Wire, -1);
EyeAnimator eyes;
Canvas canvas;
RateGate frame(33);

void setup() {
  Wire.begin(6, 7);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  eyes.setExpression(expressions::kHappy);
}

void loop() {
  if (!frame.due(millis())) return;
  eyes.update(millis());
  canvas.clear();
  eyes.draw(canvas);
  memcpy(display.getBuffer(), canvas.data(), Canvas::kBytes);

  // Mix in anything else that Adafruit GFX can draw.
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 56);
  display.print(millis() / 1000);
  display.display();
}
