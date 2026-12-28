// The whole pet without any hardware: samples in, pixels out. The firmware, the unit tests
// and the browser simulator all run this class. SPDX-License-Identifier: MIT
#pragma once
#include "Behavior.h"
#include "Canvas.h"
#include "Eyes.h"
#include "Motion.h"
#include "Personality.h"
#include "Power.h"

namespace nudgling {

class Pet {
 public:
  explicit Pet(uint32_t seed = 1, const EyeConfig& eyes = EyeConfig(), const MotionConfig& motion = MotionConfig(),
               const Personality& personality = personalities::sunny());
  Pet(const Pet&) = delete;
  Pet& operator=(const Pet&) = delete;

  /// One accelerometer reading. Call at a steady 50 to 200 Hz.
  void onAccel(uint32_t nowMs, const Accel& a);
  /// The sensor's own click detector fired.
  void onTap(uint32_t nowMs) { motion.onTapHint(nowMs); }
  /// Injects an event directly, bypassing motion detection.
  bool onEvent(Event e, uint32_t nowMs);
  /// Tells the pet that motion woke it from sleep.
  void onWake(uint32_t nowMs);

  void update(uint32_t nowMs);
  void render(Canvas& c) const {
    c.clear();
    eyes.draw(c);
  }

  /// Most recent event the pet reacted to. For logs and the simulator.
  Event lastEvent() const { return lastEvent_; }
  uint32_t reactions() const { return reactions_; }

  EyeAnimator eyes;
  MotionDetector motion;
  Behavior behavior;

 private:
  Orientation orientation_ = Orientation::Upright;
  Event lastEvent_ = Event::Count;
  uint32_t reactions_ = 0;
};

}  // namespace nudgling
