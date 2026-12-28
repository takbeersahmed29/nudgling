// ESP32 light and deep sleep with GPIO wake-up. SPDX-License-Identifier: MIT
#pragma once
#ifdef ARDUINO_ARCH_ESP32
#include <Arduino.h>

namespace nudgling {
namespace sleepcontrol {

/// How an attempt to sleep ended. Only WokeByPin means that somebody moved the pet.
enum class Result : uint8_t {
  WokeByPin,
  WokeByTimer,
  WokeOther,     ///< a source that was never asked for
  Rejected,      ///< the chip refused to sleep
  NoWakeSource,  ///< a wake-up source could not be set up, so sleep was not attempted
};
const char* toString(Result r);

/// True if this pin can wake the chip from light sleep.
bool canWakeFromLightSleep(int pin);
/// True if this pin can wake the chip from deep sleep. On the ESP32-C3 only GPIO0 to GPIO5 can.
bool canWakeFromDeepSleep(int pin);
/// Suspends until `pin` goes high or `maxMs` passes (0 = no time limit). RAM is kept.
Result lightSleep(int pin, uint32_t maxMs);
/// Does not return if it works: the chip restarts when `pin` goes high, or after `maxMs` if that
/// is not 0. If it does return, the chip is still awake and the result says why.
Result deepSleep(int pin, uint32_t maxMs = 0);

/// Why this boot happened.
enum class Boot : uint8_t { PowerOn, WokeByPin, WokeByTimer };
Boot bootReason();
inline bool wokeFromDeepSleep() { return bootReason() == Boot::WokeByPin; }
/// True while a computer is talking to the chip's own USB port.
bool usbHostPresent();

}  // namespace sleepcontrol
}  // namespace nudgling
#endif
