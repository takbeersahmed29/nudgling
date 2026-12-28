// SPDX-License-Identifier: MIT
#include "Pet.h"

namespace nudgling {

Pet::Pet(uint32_t seed, const EyeConfig& e, const MotionConfig& m, const Personality& p)
    : eyes(e, seed), motion(m), behavior(eyes, p, seed ^ 0x9E3779B9u) {}

bool Pet::onEvent(Event e, uint32_t now) {
  const bool reacted = behavior.handle(e, now);
  if (reacted) {
    lastEvent_ = e;
    ++reactions_;
  }
  return reacted;
}

void Pet::onWake(uint32_t now) {
  motion.reset();
  orientation_ = Orientation::Upright;
  if (behavior.mood() == Mood::Asleep) {
    onEvent(Event::Wake, now);
  } else {  // fresh boot after deep sleep
    behavior.sleep(now);
    onEvent(Event::Wake, now);
  }
}

void Pet::onAccel(uint32_t now, const Accel& a) {
  motion.update(now, a);
  for (MotionEvent m = motion.poll(); m != MotionEvent::None; m = motion.poll()) {
    switch (m) {
      case MotionEvent::Tap: onEvent(Event::Tap, now); break;
      case MotionEvent::DoubleTap: onEvent(Event::DoubleTap, now); break;
      case MotionEvent::Shake: onEvent(Event::Shake, now); break;
      case MotionEvent::PickUp: onEvent(Event::PickUp, now); break;
      case MotionEvent::PutDown: onEvent(Event::PutDown, now); break;
      case MotionEvent::None: break;
    }
  }
  const Orientation o = motion.orientation();
  if (o != orientation_) {
    if (o == Orientation::UpsideDown)
      onEvent(Event::UpsideDown, now);
    else if (orientation_ == Orientation::UpsideDown && o == Orientation::Upright)
      onEvent(Event::Righted, now);
    // Passing through a side on the way back up still counts as having been upside down.
    if (!(orientation_ == Orientation::UpsideDown && o != Orientation::Upright)) orientation_ = o;
  }
  if (motion.held()) behavior.keepAwake(now);
  behavior.setTilt(motion.tiltX(), motion.tiltY());
}

void Pet::update(uint32_t now) {
  behavior.update(now);
  eyes.update(now);
}

}  // namespace nudgling
