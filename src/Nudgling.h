// Nudgling: a desk companion with animated eyes. https://github.com/takbeersahmed29/nudgling
// Include this for the full pet, or NudglingCore.h for only the hardware-free parts.
// SPDX-License-Identifier: MIT
#pragma once
#include "NudglingCore.h"
#ifdef ARDUINO
#include "drivers/Lis3dh.h"
#include "drivers/OledDisplay.h"
#endif
#ifdef ARDUINO_ARCH_ESP32
#include "app/NudglingApp.h"
#include "drivers/SleepControl.h"
#endif
