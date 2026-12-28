// ESP32 light and deep sleep with GPIO wake-up. SPDX-License-Identifier: MIT
#pragma once
#ifdef ARDUINO_ARCH_ESP32
#include <Arduino.h>

namespace nudgling {
namespace sleepcontrol {

/// True if this pin can wake the chip from deep sleep. On the ESP32-C3 only GPIO0 to GPIO5 can.
bool canWakeFromDeepSleep(int pin);
/// Suspends until `pin` goes high or `maxMs` passes (0 = no time limit). Returns true if the
/// pin caused the wake-up. RAM and peripherals are kept.
bool lightSleep(int pin, uint32_t maxMs);
/// Never returns. The chip restarts when `pin` goes high.
[[noreturn]] void deepSleep(int pin);
/// True if this boot is a wake-up from deepSleep() caused by the pin.
bool wokeFromDeepSleep();
/// True while a computer is talking to the chip's own USB port.
bool usbHostPresent();

}  // namespace sleepcontrol
}  // namespace nudgling
#endif
