// Makes two new expressions. An expression is plain data, so there is no drawing code.
// Tip: design one with the sliders in the browser simulator and paste the result here.
// SPDX-License-Identifier: MIT
#include <Nudgling.h>
using namespace nudgling;

// Start from scratch. EyeShape fields, in order:
//   width, height, radius, outward, down,
//   topInner, topOuter, bottomInner, bottomOuter, topArc, bottomArc
const Expression kSuspicious{
    "suspicious",
    {1.10f, 0.80f, 0.6f, 0, 0, 0.40f, 0.25f, 0.25f, 0.25f, 0, 0},  // left
    {0.95f, 0.95f, 0.8f, 0, 0, 0.20f, 0.10f, 0.15f, 0.15f, 0, 0},  // right
};

// Or change a built-in one.
Expression smug() {
  Expression e = expressions::kHappy;
  e.name = "smug";
  e.left.topInner = e.left.topOuter = 0.35f;  // half-closed upper lids
  e.right.topInner = e.right.topOuter = 0.35f;
  e.blinkRate = 0.4f;
  return e;
}

OledDisplay oled;
EyeAnimator eyes;
Canvas canvas;
RateGate frame(25), change(3000);
bool which = false;

void setup() {
  Serial.begin(115200);
  Wire.begin(6, 7, 400000);
  if (!oled.begin()) Serial.println("No display found.");
}

void loop() {
  const uint32_t now = millis();
  if (change.due(now)) {
    which = !which;
    eyes.setExpression(which ? kSuspicious : smug(), 400);
    eyes.lookAt(which ? -0.7f : 0.0f, 0);
  }
  if (frame.due(now)) {
    eyes.update(now);
    canvas.clear();
    eyes.draw(canvas);
    oled.show(canvas);
  }
}
