// Converts between how parts are mounted and how the pet sees the world.
// SPDX-License-Identifier: MIT
#pragma once
#include <math.h>

#include "Motion.h"

namespace nudgling {

/// Which sensor axis points along each pet axis: 1 = X, 2 = Y, 3 = Z, negative = reversed.
/// The default suits a sensor board standing upright with its X arrow pointing screen right,
/// its Y arrow up and its component side facing the user.
struct Mounting {
  int8_t right = 1;
  int8_t up = 2;
  int8_t towardsUser = 3;
  /// Degrees the face leans back when the pet stands on a level desk. Removes that lean so the
  /// pet does not think it is being tilted.
  float faceLeanDeg = 0;

  /// Each axis used exactly once.
  bool valid() const {
    const int a = right < 0 ? -right : right, b = up < 0 ? -up : up, c = towardsUser < 0 ? -towardsUser : towardsUser;
    return a >= 1 && b >= 1 && c >= 1 && a <= 3 && b <= 3 && c <= 3 && a != b && b != c && a != c;
  }

  Accel apply(const Accel& s) const {
    const Accel m{pick(s, right), pick(s, up), pick(s, towardsUser)};
    if (faceLeanDeg == 0) return m;
    const float t = faceLeanDeg * 0.01745329f, c = cosf(t), k = sinf(t);
    return {m.x, m.y * c + m.z * k, m.z * c - m.y * k};
  }

 private:
  static float pick(const Accel& s, int8_t axis) {
    const float v = (axis == 1 || axis == -1) ? s.x : (axis == 2 || axis == -2) ? s.y : s.z;
    return axis < 0 ? -v : v;
  }
};

/// Rough state of charge for a resting single LiPo cell, 0..100. Under load it reads low.
int batteryPercent(int millivolts);

}  // namespace nudgling
