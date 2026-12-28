// SPDX-License-Identifier: MIT
#include "Power.h"

namespace nudgling {

const char* toString(PowerMode m) {
  switch (m) {
    case PowerMode::Active: return "active";
    case PowerMode::Dimmed: return "dimmed";
    case PowerMode::LightSleep: return "light sleep";
    case PowerMode::DeepSleep: return "deep sleep";
  }
  return "?";
}

void PowerConfig::sanitize() {
  activeFps = clampT<uint8_t>(activeFps, 5, 100);
  dimmedFps = clampT<uint8_t>(dimmedFps, 1, activeFps);
  if (deepSleepAfterMs < displayOffAfterMs) deepSleepAfterMs = displayOffAfterMs;
}

PowerPolicy::PowerPolicy(const PowerConfig& cfg) : cfg_(cfg) { cfg_.sanitize(); }

void PowerPolicy::setConfig(const PowerConfig& cfg) {
  cfg_ = cfg;
  cfg_.sanitize();
}

PowerMode PowerPolicy::decide(Mood mood, uint32_t asleepMs, bool inhibit) const {
  if (!cfg_.enabled) return PowerMode::Active;
  if (mood == Mood::Idle || mood == Mood::Reacting) return PowerMode::Active;
  if (mood == Mood::Drowsy || inhibit) return PowerMode::Dimmed;
  if (cfg_.allowDeepSleep && asleepMs >= cfg_.deepSleepAfterMs) return PowerMode::DeepSleep;
  if (cfg_.allowLightSleep && asleepMs >= cfg_.displayOffAfterMs) return PowerMode::LightSleep;
  return PowerMode::Dimmed;
}

uint32_t PowerPolicy::lightSleepBudget(uint32_t asleepMs) const {
  if (!cfg_.allowDeepSleep) return 0;
  return asleepMs >= cfg_.deepSleepAfterMs ? 1 : cfg_.deepSleepAfterMs - asleepMs;
}

uint32_t PowerPolicy::framePeriodMs(PowerMode m) const {
  return 1000u / (m == PowerMode::Active ? cfg_.activeFps : cfg_.dimmedFps);
}

}  // namespace nudgling
