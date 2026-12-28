// LIS3DH accelerometer: samples, hardware tap detection and motion wake-up.
// SPDX-License-Identifier: MIT
#pragma once
#ifdef ARDUINO
#include <Arduino.h>
#include <Wire.h>

#include "../core/Motion.h"

namespace nudgling {

class Lis3dh {
 public:
  explicit Lis3dh(TwoWire& wire = Wire) : wire_(wire) {}

  /// Finds the sensor at 0x18 or 0x19 and starts it at 400 Hz, +/-4 g.
  /// `tapG` is the hardware tap threshold: lower = more sensitive.
  bool begin(float tapG = 1.1f);
  /// Latest sample in g, in the sensor's own axes.
  bool read(Accel& out);
  /// True once per tap found by the click engine.
  bool tapped();
  /// Low-power mode (25 Hz) in which any movement above `wakeG` drives INT1 high until read.
  bool armWake(float wakeG = 0.10f);
  /// Returns to normal sampling after armWake().
  bool resume() { return configure(); }

  uint8_t address() const { return addr_; }

 private:
  bool configure();
  bool write(uint8_t reg, uint8_t value);
  bool read(uint8_t reg, uint8_t* out, uint8_t n);

  TwoWire& wire_;
  uint8_t addr_ = 0;
  float tapG_ = 1.1f;
};

}  // namespace nudgling
#endif
