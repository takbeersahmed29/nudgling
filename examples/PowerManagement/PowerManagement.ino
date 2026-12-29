// Tests sleep on its own: counts down, sleeps, and wakes when moved. For measuring current.
// Battery power OFF before USB: upload first, unplug USB, then switch on and measure on battery.
// Wiring: as MotionDetection, plus LIS3DH INT1 -> GPIO3. An OLED is optional.
// The USB serial port disappears while the chip sleeps. That is expected.
// SPDX-License-Identifier: MIT
#include <Nudgling.h>
using namespace nudgling;

constexpr int kIntPin = 3;
constexpr uint32_t kLightSleepMs = 20000;
constexpr uint32_t kDeepSleepMs = 60000;  // a way back if the INT1 wire is loose. 0 = no time limit

OledDisplay oled;
Lis3dh sensor;
RTC_DATA_ATTR int wakes = 0;

void stop(const char* why) {
  Serial.println(why);
  while (true) delay(1000);
}

void countdown(const char* what) {
  for (int s = 5; s > 0; --s) {
    Serial.printf("%s in %d...\n", what, s);
    delay(1000);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // time for the serial monitor to reconnect
  const sleepcontrol::Boot boot = sleepcontrol::bootReason();
  if (boot == sleepcontrol::Boot::WokeByPin) Serial.printf("Woken from deep sleep by motion, %d so far\n", ++wakes);
  if (boot == sleepcontrol::Boot::WokeByTimer)
    Serial.println("Deep sleep ended by the timer. Was it moved? Check INT1.");

  Wire.begin(6, 7, 400000);
  if (!sensor.begin()) stop("No LIS3DH, so nothing could wake the chip. Stopping here.");
  if (!sleepcontrol::canWakeFromDeepSleep(kIntPin))
    stop("This pin cannot wake the chip from deep sleep. Stopping here.");
  if (oled.begin()) oled.setPower(false);
}

void loop() {
  countdown("Light sleep");
  if (!sensor.armWake(0.10f)) stop("The LIS3DH did not accept its wake-up settings.");
  const sleepcontrol::Result light = sleepcontrol::lightSleep(kIntPin, kLightSleepMs);
  if (!sensor.resume()) stop("The LIS3DH did not come back.");
  delay(1500);
  Serial.printf("Light sleep: %s\n", toString(light));

  countdown("Deep sleep");
  if (!sensor.armWake(0.10f)) stop("The LIS3DH did not accept its wake-up settings.");
  const sleepcontrol::Result deep = sleepcontrol::deepSleep(kIntPin, kDeepSleepMs);  // continues in setup()
  Serial.printf("Still awake: %s\n", toString(deep));
  sensor.resume();
}
