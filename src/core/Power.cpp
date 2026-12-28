// SPDX-License-Identifier: MIT
#include "Power.h"

namespace nudgling {

const char* toString(PowerMode m) {
  switch (m) {
    case PowerMode::Active: return "active";
    case PowerMode::Dimmed: return "dimmed";
    case PowerMode::ScreenOff: return "screen off";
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

PowerMode PowerPolicy::decide(Mood mood, uint32_t asleepMs, const SleepPermit& permit) const {
  if (!cfg_.enabled) return PowerMode::Active;
  if (mood == Mood::Idle || mood == Mood::Reacting) return PowerMode::Active;
  if (mood == Mood::Drowsy || asleepMs < cfg_.displayOffAfterMs) return PowerMode::Dimmed;
  if (cfg_.allowDeepSleep && permit.deepSleep && asleepMs >= cfg_.deepSleepAfterMs) return PowerMode::DeepSleep;
  if (cfg_.allowLightSleep && permit.lightSleep) return PowerMode::LightSleep;
  return permit.screenOff ? PowerMode::ScreenOff : PowerMode::Dimmed;
}

uint32_t PowerPolicy::lightSleepBudget(uint32_t asleepMs, bool deepSleepPermitted) const {
  if (!cfg_.allowDeepSleep || !deepSleepPermitted) return 0;
  constexpr uint32_t kShortest = 100;  // the ESP32 refuses to sleep for less than its own overhead
  const uint32_t left = asleepMs < cfg_.deepSleepAfterMs ? cfg_.deepSleepAfterMs - asleepMs : 0;
  return left > kShortest ? left : kShortest;
}

uint32_t PowerPolicy::framePeriodMs(PowerMode m) const {
  return 1000u / (m == PowerMode::Active ? cfg_.activeFps : cfg_.dimmedFps);
}

}  // namespace nudgling
