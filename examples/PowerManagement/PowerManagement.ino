// Tests sleep on its own: counts down, sleeps, and wakes when moved. For measuring current.
// Wiring: as MotionDetection, plus LIS3DH INT1 -> GPIO3. An OLED is optional.
// The USB serial port disappears while the chip sleeps. That is expected.
// SPDX-License-Identifier: MIT
#include <Nudgling.h>
using namespace nudgling;

constexpr int kIntPin = 3;
constexpr uint32_t kLightSleepMs = 20000;

OledDisplay oled;
Lis3dh sensor;
RTC_DATA_ATTR int wakes = 0;

void countdown(const char* what) {
  for (int s = 5; s > 0; --s) {
    Serial.printf("%s in %d...\n", what, s);
    delay(1000);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // time for the serial monitor to reconnect
  if (sleepcontrol::wokeFromDeepSleep()) Serial.printf("Woken from deep sleep by motion, %d so far\n", ++wakes);

  Wire.begin(6, 7, 400000);
  if (!sensor.begin()) {
    Serial.println("No LIS3DH, so nothing could wake the chip. Stopping here.");
    while (true) delay(1000);
  }
  if (!sleepcontrol::canWakeFromDeepSleep(kIntPin))
    Serial.printf("GPIO%d cannot wake this chip from deep sleep!\n", kIntPin);
  if (oled.begin()) oled.setPower(false);
}

void loop() {
  countdown("Light sleep");
  sensor.armWake(0.10f);
  const bool moved = sleepcontrol::lightSleep(kIntPin, kLightSleepMs);
  sensor.resume();
  delay(1500);
  Serial.println(moved ? "Woken by motion" : "Woken by the timer");

  countdown("Deep sleep");
  sensor.armWake(0.10f);
  sleepcontrol::deepSleep(kIntPin);  // continues in setup() when you move it
}
