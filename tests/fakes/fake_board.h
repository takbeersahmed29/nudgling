// A pretend ESP32 with a LIS3DH and an OLED on its I2C bus, for running the real NudglingApp and
// the real drivers on a computer. It models only what the app relies on, following the datasheets.
// It is not evidence that real hardware behaves the same way. SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

#include <map>
#include <string>
#include <vector>

#include "esp_err.h"

namespace fake {

/// Thrown where the real chip would switch off. The next begin() is then the reboot.
struct DeepSleep {
  uint64_t pinMask;
  uint64_t timerUs;
};
/// Thrown when the chip goes to sleep and nothing could ever wake it. Always a bug.
struct SleptForever {};

struct Board {
  // ---- What a test can break ----
  bool sensorPresent = true, displayPresent = true;
  bool intWireConnected = true;  ///< false: INT1 never reaches the ESP32
  bool intStuckHigh = false;     ///< short circuit to 3.3 V
  int failWritesTo = -1;         ///< this LIS3DH register refuses to be written
  bool dieInWakeMode = false;    ///< the sensor stops answering once it is armed
  bool selfTriggers = false;     ///< threshold too low: motion is reported at once
  esp_err_t gpioWakeEnable = ESP_OK, gpioWakeSource = ESP_OK, timerWake = ESP_OK;
  esp_err_t lightSleepStart = ESP_OK, deepSleepWake = ESP_OK, deepSleepStart = ESP_OK;
  int oddWakeCause = -1;       ///< light sleep ends at once with this cause
  bool timerHidesPin = false;  ///< both fire, and the chip only reports the timer
  int64_t movesInMs = -1;      ///< the pet is moved this long after falling asleep

  // ---- State ----
  uint64_t us = 0;
  uint8_t reg[128] = {};
  int16_t axis[3] = {0, 16000, 0};  ///< sensor output, left aligned: +1 g on Y at +/-2 g... see accel()
  bool latched = false;
  bool displayOn = false;
  int adcMilliVolts = 0;
  bool usbHost = false;
  int bootCause = 0, lastCause = 0;
  bool gpioArmed = false, gpioSource = false;
  uint64_t timerUs = 0, deepMask = 0;
  int lightSleeps = 0;
  std::string log, input;
  std::map<std::string, uint32_t> flash;  ///< Preferences

  int intLevel() const;
  void motion();  ///< the sensor feels something
  void reboot(int cause);
  uint32_t ms() const { return uint32_t(us / 1000); }
  bool said(const char* text) const { return log.find(text) != std::string::npos; }
};
extern Board board;

}  // namespace fake
