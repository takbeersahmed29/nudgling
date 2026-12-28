// The complete pet: wires Pet to the display, sensor, sleep modes and a serial console.
// SPDX-License-Identifier: MIT
#pragma once
#ifdef ARDUINO_ARCH_ESP32
#include <Arduino.h>
#include <Wire.h>

#include "../NudglingCore.h"
#include "../drivers/Lis3dh.h"
#include "../drivers/OledDisplay.h"
#include "../drivers/SleepControl.h"

// Compile-time switches. Define these as build flags, or at the top of config.h.
//   NUDGLING_NO_LOG      no serial log
//   NUDGLING_NO_CONSOLE  no serial commands
#ifdef NUDGLING_NO_LOG
#define NUDGLING_LOG(...) ((void)0)
#else
#define NUDGLING_LOG(fmt, ...) Serial.printf("[%8lu] " fmt "\n", (unsigned long)millis(), ##__VA_ARGS__)
#endif

namespace nudgling {

struct AppConfig {
  // Wiring. -1 = not connected.
  int8_t pinSda = 6;
  int8_t pinScl = 7;
  int8_t pinMotionInt = 3;  ///< LIS3DH INT1. Must be GPIO0..5 on the ESP32-C3 for deep sleep.
  int8_t pinBatterySense = -1;
  float batteryDivider = 2.0f;  ///< battery volts per volt at the pin
  int batteryEmptyMv = 3300;    ///< below this the pet goes to sleep to protect the cell
  uint32_t i2cHz = 400000;

  OledDisplay::Config display;
  Mounting mounting;
  float tapG = 1.1f;    ///< hardware tap threshold
  float wakeG = 0.10f;  ///< movement that wakes the pet from sleep

  EyeConfig eyes;
  MotionConfig motion;
  PowerConfig power;
  Personality personality = personalities::sunny();
  bool stayAwakeOnUsb = true;  ///< no light or deep sleep while a computer is connected
};

class NudglingApp {
 public:
  /// Starts everything. Missing parts are logged, and the pet runs with what it has.
  void begin(const AppConfig& cfg);
  /// Call from loop(). Returns quickly, except while the pet is asleep.
  void loop();

  Pet& pet() { return *pet_; }
  bool hasDisplay() const { return displayOk_; }
  bool hasSensor() const { return sensorOk_; }
  /// Battery voltage in millivolts, or 0 without a sense pin.
  int batteryMillivolts();

 private:
  void sampleMotion(uint32_t now);
  void applyPower(uint32_t now);
  void goLightSleep(uint32_t now);
  [[noreturn]] void goDeepSleep();
  void checkBattery(uint32_t now);
  void logChanges();
#ifndef NUDGLING_NO_CONSOLE
  void pollConsole(uint32_t now);
  void runCommand(char* line, uint32_t now);
#endif

  AppConfig cfg_;
  Pet* pet_ = nullptr;
  PowerPolicy policy_;
  OledDisplay display_;
  Lis3dh sensor_;
  Canvas canvas_;
  RateGate sampleGate_{10}, frameGate_{25}, batteryGate_{30000}, retryGate_{3000};
  PowerMode mode_ = PowerMode::Active;
  bool displayOk_ = false, sensorOk_ = false, usb_ = false;
  uint8_t sensorErrors_ = 0;
  Mood loggedMood_ = Mood::Idle;
  uint32_t loggedReactions_ = 0;
#ifndef NUDGLING_NO_CONSOLE
  char line_[40];
  uint8_t lineLen_ = 0;
  bool stream_ = false;
#endif
};

}  // namespace nudgling
#endif
