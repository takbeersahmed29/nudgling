// Small helpers shared by the portable core. SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

namespace nudgling {

template <class T>
constexpr T clampT(T v, T lo, T hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
constexpr float lerpf_(float a, float b, float t) { return a + (b - a) * t; }
/// Smoothstep easing: zero slope at both ends.
constexpr float easeInOut(float t) { return t * t * (3.0f - 2.0f * t); }

/// Milliseconds from `then` to `now`. Correct across the 49.7 day millis() rollover.
constexpr uint32_t elapsed(uint32_t now, uint32_t then) { return now - then; }

/// xorshift32. Small, seedable and identical on the ESP32, in tests and in the simulator.
class Rng {
 public:
  explicit Rng(uint32_t seed = 0x6E75646Bu) { this->seed(seed); }
  void seed(uint32_t s) { s_ = s ? s : 1u; }
  uint32_t next() {
    s_ ^= s_ << 13;
    s_ ^= s_ >> 17;
    s_ ^= s_ << 5;
    return s_;
  }
  /// Uniform integer in [lo, hi].
  uint32_t range(uint32_t lo, uint32_t hi) { return hi <= lo ? lo : lo + next() % (hi - lo + 1); }
  /// Uniform float in [0, 1).
  float unit() { return float(next() >> 8) / 16777216.0f; }
  float range(float lo, float hi) { return lo + (hi - lo) * unit(); }

 private:
  uint32_t s_;
};

/// Fixed-rate gate for loop(): due() is true at most once per period, without blocking.
/// After a stall it resynchronises instead of firing a burst of catch-up frames.
class RateGate {
 public:
  explicit RateGate(uint32_t periodMs) : period_(periodMs ? periodMs : 1) {}
  void setPeriod(uint32_t ms) { period_ = ms ? ms : 1; }
  uint32_t period() const { return period_; }
  bool due(uint32_t now) {
    if (!started_) {
      started_ = true;
      last_ = now;
      return true;
    }
    const uint32_t late = elapsed(now, last_);
    if (late < period_) return false;
    last_ = late >= 2 * period_ ? now : last_ + period_;
    return true;
  }
  /// Milliseconds until due() would next return true.
  uint32_t remaining(uint32_t now) const {
    if (!started_) return 0;
    const uint32_t e = elapsed(now, last_);
    return e >= period_ ? 0 : period_ - e;
  }

 private:
  uint32_t period_;
  uint32_t last_ = 0;
  bool started_ = false;
};

}  // namespace nudgling
