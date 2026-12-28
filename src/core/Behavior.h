// The emotional state machine. SPDX-License-Identifier: MIT
#pragma once
#include "Eyes.h"
#include "Personality.h"

namespace nudgling {

///           quiet for drowsyAfterMs      quiet for sleepAfterMs
///   Idle  ---------------------------> Drowsy ------------------> Asleep
///    ^ |                                 |                          |
///    | | event                           | event                    | event (plays Wake)
///    | v                                 v                          v
///   Reacting <------------------------------------------------------
enum class Mood : uint8_t { Idle, Reacting, Drowsy, Asleep };
const char* toString(Mood m);

/// Decides which expression to show and where to look, and drives an EyeAnimator.
class Behavior {
 public:
  explicit Behavior(EyeAnimator& eyes, const Personality& p = personalities::sunny(), uint32_t seed = 1);

  void setPersonality(const Personality& p);
  const Personality& personality() const { return p_; }

  /// Reports something that happened. Returns true if the pet reacted to it.
  bool handle(Event e, uint32_t nowMs);
  /// Current tilt from MotionDetector::tiltX()/tiltY(). Makes the eyes roll downhill.
  void setTilt(float x, float y);
  /// Counts as attention without causing a reaction, for example while being held.
  void keepAwake(uint32_t nowMs);
  void update(uint32_t nowMs);

  /// Puts the pet to sleep right away.
  void sleep(uint32_t nowMs);
  /// Shows an expression for a while, on top of normal behaviour. ms = 0 holds it forever.
  void show(const Expression& e, uint32_t nowMs, uint16_t ms);
  /// Ends show() or the running reaction.
  void release(uint32_t nowMs);

  Mood mood() const { return mood_; }
  uint32_t asleepFor(uint32_t nowMs) const { return mood_ == Mood::Asleep ? elapsed(nowMs, moodSince_) : 0; }

 private:
  void start(const Reaction& r, uint32_t now);
  void enter(Mood m, uint32_t now);
  void rest(uint32_t now);
  void updateIdle(uint32_t now);
  void updateGaze(uint32_t now);
  void ensureStarted(uint32_t now);
  void wear(const Expression* e, uint16_t ms = 0);

  EyeAnimator& eyes_;
  Personality p_;
  Rng rng_;
  Mood mood_ = Mood::Idle;
  uint32_t moodSince_ = 0;
  uint32_t lastAttention_ = 0;
  bool started_ = false;

  Reaction active_;
  Expression shown_;  // storage for show(), so callers may pass temporaries
  bool second_ = false, hold_ = false;
  uint32_t stageSince_ = 0;

  uint32_t lastEvent_[kEventCount] = {};
  bool seen_[kEventCount] = {};

  uint8_t shakes_ = 0;
  uint32_t firstShake_ = 0;

  bool idleMood_ = false;
  uint32_t idleAt_ = 0, idleUntil_ = 0, glanceAt_ = 0;
  float glanceX_ = 0, glanceY_ = 0, tiltX_ = 0, tiltY_ = 0;
};

}  // namespace nudgling
