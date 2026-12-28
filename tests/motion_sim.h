// Synthetic accelerometer signals. These are idealised shapes, not recordings: they test the
// logic, not the tuning. SPDX-License-Identifier: MIT
#pragma once
#include <math.h>

#include "NudglingCore.h"

namespace sim {
using namespace nudgling;

/// Drives a sink at 100 Hz with a fixed noise level. Sink needs onSample(now, Accel).
template <class Sink>
struct Rig {
  Sink& sink;
  uint32_t now;
  Rng rng{42};
  float noise = 0.008f;  // about what a LIS3DH shows at rest
  Accel base{0, 1, 0};

  explicit Rig(Sink& s, uint32_t start = 1000) : sink(s), now(start) {}

  void sample(Accel a) {
    a.x += rng.range(-noise, noise);
    a.y += rng.range(-noise, noise);
    a.z += rng.range(-noise, noise);
    sink.onSample(now, a);
    now += 10;
  }
  void still(uint32_t ms) {
    for (uint32_t e = 0; e < ms; e += 10) sample(base);
  }
  /// Back and forth along (dx, dy, dz).
  void shake(uint32_t ms, float g, float hz, float dx = 1, float dy = 0, float dz = 0) {
    for (uint32_t e = 0; e < ms; e += 10) {
      const float s = g * sinf(6.2832f * hz * float(e) / 1000.0f);
      sample({base.x + s * dx, base.y + s * dy, base.z + s * dz});
    }
  }
  /// Turns smoothly to a new resting direction, with some hand tremor.
  void turnTo(Accel to, uint32_t ms, float tremor = 0.05f) {
    const Accel from = base;
    for (uint32_t e = 0; e < ms; e += 10) {
      const float k = easeInOut(float(e) / float(ms));
      Accel a{lerpf_(from.x, to.x, k), lerpf_(from.y, to.y, k), lerpf_(from.z, to.z, k)};
      a.x += rng.range(-tremor, tremor);
      a.y += rng.range(-tremor, tremor);
      sample(a);
    }
    base = to;
  }
  void hold(uint32_t ms, float tremor = 0.16f) {
    for (uint32_t e = 0; e < ms; e += 10)
      sample({base.x + rng.range(-tremor, tremor), base.y + rng.range(-tremor, tremor),
              base.z + rng.range(-tremor, tremor)});
  }
  /// One-sample spike, as a software-only sensor would see a tap.
  void spike(float g) { sample({base.x, base.y, base.z + g}); }
};
}  // namespace sim
