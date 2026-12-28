// Prints motion events. No display needed. Use it to check wiring and tune thresholds.
// Wiring: LIS3DH SDA -> GPIO6, SCL -> GPIO7, VCC -> 3V3, GND -> G.
// Open Tools > Serial Plotter to see the signal, or the Serial Monitor to see the events.
// SPDX-License-Identifier: MIT
#include <Nudgling.h>
using namespace nudgling;

constexpr bool kPlot = false;  // true = stream numbers for the Serial Plotter

Lis3dh sensor;
MotionDetector motion;
Mounting mounting;  // adjust if "up" does not read +1 on y
RateGate sample(10), report(1000);

void setup() {
  Serial.begin(115200);
  Wire.begin(6, 7, 400000);
  while (!sensor.begin()) {
    Serial.println("No LIS3DH found at 0x18 or 0x19. Check the wiring.");
    delay(1000);
  }
  Serial.println("Ready. Tap, shake, lift or turn the sensor.");
}

void loop() {
  const uint32_t now = millis();
  if (!sample.due(now)) return;

  Accel raw;
  if (!sensor.read(raw)) return;
  if (sensor.tapped()) motion.onTapHint(now);
  const Accel a = mounting.apply(raw);
  motion.update(now, a);

  for (MotionEvent e = motion.poll(); e != MotionEvent::None; e = motion.poll()) Serial.println(toString(e));

  if (kPlot) {
    Serial.printf("x:%.2f,y:%.2f,z:%.2f,intensity:%.2f\n", a.x, a.y, a.z, motion.intensity());
  } else if (report.due(now)) {
    Serial.printf("  x %+.2f  y %+.2f  z %+.2f  intensity %.3f  %s\n", a.x, a.y, a.z, motion.intensity(),
                  toString(motion.orientation()));
  }
}
