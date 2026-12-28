// Decides how much power the pet may use. Hardware-free. SPDX-License-Identifier: MIT
#pragma once
#include "Behavior.h"

namespace nudgling {

enum class PowerMode : uint8_t {
  Active,      ///< full brightness, full frame rate
  Dimmed,      ///< drowsy or just fell asleep: dim display, low frame rate
  LightSleep,  ///< display off, CPU suspended, RAM kept
  DeepSleep,   ///< everything off except the accelerometer; waking reboots the ESP32
};
const char* toString(PowerMode m);

struct PowerConfig {
  bool enabled = true;  ///< false = never sleep
  bool allowLightSleep = true;
  bool allowDeepSleep = true;
  uint32_t displayOffAfterMs = 25000;  ///< time asleep before the display turns off
  uint32_t deepSleepAfterMs = 600000;  ///< time asleep before deep sleep
  uint8_t activeFps = 40, dimmedFps = 15;
  uint8_t activeContrast = 0xCF, dimmedContrast = 0x10;

  void sanitize();
};

class PowerPolicy {
 public:
  explicit PowerPolicy(const PowerConfig& cfg = PowerConfig());
  void setConfig(const PowerConfig& cfg);
  const PowerConfig& config() const { return cfg_; }

  /// `inhibit` blocks both sleep modes, for example while a USB host is connected.
  PowerMode decide(Mood mood, uint32_t asleepMs, bool inhibit) const;
  /// How long a light sleep may last before deep sleep is due. 0 = no limit.
  uint32_t lightSleepBudget(uint32_t asleepMs) const;
  uint32_t framePeriodMs(PowerMode m) const;
  uint8_t contrast(PowerMode m) const { return m == PowerMode::Active ? cfg_.activeContrast : cfg_.dimmedContrast; }

 private:
  PowerConfig cfg_;
};

}  // namespace nudgling
