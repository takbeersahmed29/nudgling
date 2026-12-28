// SPDX-License-Identifier: MIT
#include "Behavior.h"

#include <math.h>

namespace nudgling {

namespace {
bool reached(uint32_t now, uint32_t deadline) { return int32_t(now - deadline) >= 0; }
}  // namespace

const char* toString(Mood m) {
  switch (m) {
    case Mood::Idle: return "idle";
    case Mood::Reacting: return "reacting";
    case Mood::Drowsy: return "drowsy";
    case Mood::Asleep: return "asleep";
  }
  return "?";
}

Behavior::Behavior(EyeAnimator& eyes, const Personality& p, uint32_t seed)
    : eyes_(eyes), rng_(seed), shown_(expressions::kNeutral) {
  setPersonality(p);
}

void Behavior::setPersonality(const Personality& p) {
  p_ = p;
  p_.sanitize();
  eyes_.setBlinkIntervalScale(p_.blinkIntervalScale);
  shakes_ = 0;
  if (started_ && mood_ == Mood::Idle) wear(p_.resting);
}

void Behavior::wear(const Expression* e, uint16_t ms) {
  if (ms)
    eyes_.setExpression(*e, ms);
  else
    eyes_.setExpression(*e);
}

void Behavior::ensureStarted(uint32_t now) {
  if (started_) return;
  started_ = true;
  lastAttention_ = moodSince_ = now;
  rest(now);
}

void Behavior::enter(Mood m, uint32_t now) {
  mood_ = m;
  moodSince_ = now;
}

void Behavior::rest(uint32_t now) {
  enter(Mood::Idle, now);
  idleMood_ = false;
  idleAt_ = now + rng_.range(p_.idleMinMs, p_.idleMaxMs);
  glanceAt_ = now + rng_.range(p_.gazeMinMs, p_.gazeMaxMs);
  wear(p_.resting);
}

void Behavior::start(const Reaction& r, uint32_t now) {
  active_ = r;
  second_ = false;
  hold_ = false;
  stageSince_ = now;
  enter(Mood::Reacting, now);
  // Look straight ahead while reacting; tilt still applies.
  glanceX_ = glanceY_ = 0;
  // Startled faces appear faster than contented ones fade in.
  wear(r.first, r.first == &expressions::kSurprised ? 110 : 0);
}

bool Behavior::handle(Event e, uint32_t now) {
  if (int(e) >= kEventCount) return false;
  ensureStarted(now);
  const int i = int(e);

  if (mood_ == Mood::Asleep) {
    if (e == Event::PutDown) return false;  // being set down gently does not wake it
    lastAttention_ = now;
    seen_[i] = true;
    lastEvent_[i] = now;
    const Reaction& wake = p_.react(Event::Wake);
    if (wake.first)
      start(wake, now);
    else
      rest(now);
    return true;
  }

  // Putting the pet down is not a request for attention, so it does not restart the sleep timer.
  if (e != Event::PutDown) lastAttention_ = now;

  const Reaction* r = &p_.react(e);
  if (e == Event::Shake) {
    if (!shakes_ || elapsed(now, firstShake_) > p_.annoyWindowMs) {
      shakes_ = 0;
      firstShake_ = now;
    }
    if (shakes_ < 255) ++shakes_;
    if (shakes_ >= p_.shakesToAnger && p_.angry.first)
      r = &p_.angry;
    else if (shakes_ >= p_.shakesToAnnoy && p_.annoyed.first)
      r = &p_.annoyed;
  }
  if (!r->first) return false;
  if (seen_[i] && elapsed(now, lastEvent_[i]) < r->cooldownMs) return false;
  if (mood_ == Mood::Reacting && (hold_ || r->priority < active_.priority)) return false;

  seen_[i] = true;
  lastEvent_[i] = now;
  start(*r, now);
  return true;
}

void Behavior::setTilt(float x, float y) {
  // Ignore small tilts so that a desk that is not level does not pull the eyes sideways.
  auto shape = [](float v) {
    const float a = fabsf(v);
    if (a < 0.12f) return 0.0f;
    const float s = clampT((a - 0.12f) / 0.55f, 0.0f, 1.0f);
    return v < 0 ? -s : s;
  };
  tiltX_ = shape(x);
  tiltY_ = shape(y);
}

void Behavior::keepAwake(uint32_t now) {
  if (mood_ != Mood::Asleep) lastAttention_ = now;
}

void Behavior::sleep(uint32_t now) {
  ensureStarted(now);
  if (mood_ == Mood::Asleep) return;
  shakes_ = 0;
  enter(Mood::Asleep, now);
  eyes_.lookAt(0, 0);
  wear(&expressions::kSleeping, 900);
}

void Behavior::show(const Expression& e, uint32_t now, uint16_t ms) {
  ensureStarted(now);
  lastAttention_ = now;
  shown_ = e;
  Reaction r;
  r.first = &shown_;
  r.firstMs = ms;
  r.priority = 255;
  start(r, now);
  hold_ = ms == 0;
}

void Behavior::release(uint32_t now) {
  if (mood_ != Mood::Reacting) return;
  hold_ = false;
  rest(now);
}

void Behavior::updateGaze(uint32_t now) {
  if (mood_ == Mood::Asleep) return;
  if (mood_ != Mood::Reacting && reached(now, glanceAt_)) {
    // Return to centre about a third of the time, so it looks at you too.
    if (rng_.range(uint32_t(0), uint32_t(2)) == 0) {
      glanceX_ = glanceY_ = 0;
    } else {
      glanceX_ = rng_.range(-p_.gazeReach, p_.gazeReach);
      glanceY_ = rng_.range(-p_.gazeReach, p_.gazeReach) * 0.6f;
    }
    const uint32_t slow = mood_ == Mood::Drowsy ? 3 : 1;
    glanceAt_ = now + slow * rng_.range(p_.gazeMinMs, p_.gazeMaxMs);
  }
  const float follow = p_.tiltFollow;
  eyes_.lookAt(glanceX_ * (1 - fabsf(tiltX_) * follow) + tiltX_ * follow,
               glanceY_ * (1 - fabsf(tiltY_) * follow) + tiltY_ * follow);
}

void Behavior::updateIdle(uint32_t now) {
  if (idleMood_) {
    if (reached(now, idleUntil_)) {
      idleMood_ = false;
      idleAt_ = now + rng_.range(p_.idleMinMs, p_.idleMaxMs);
      wear(p_.resting);
    }
    return;
  }
  if (!reached(now, idleAt_)) return;
  uint32_t total = 0;
  for (const IdleMood& m : p_.idle)
    if (m.expression) total += m.weight;
  if (total) {
    uint32_t pick = rng_.range(uint32_t(0), total - 1);
    for (const IdleMood& m : p_.idle) {
      if (!m.expression || !m.weight) continue;
      if (pick < m.weight) {
        idleMood_ = true;
        idleUntil_ = now + rng_.range(uint32_t(m.minMs), uint32_t(m.maxMs));
        wear(m.expression);
        return;
      }
      pick -= m.weight;
    }
  }
  idleAt_ = now + rng_.range(p_.idleMinMs, p_.idleMaxMs);
}

void Behavior::update(uint32_t now) {
  ensureStarted(now);
  const uint32_t quiet = elapsed(now, lastAttention_);

  switch (mood_) {
    case Mood::Reacting: {
      if (hold_) break;
      const uint32_t e = elapsed(now, stageSince_);
      if (!second_ && e >= active_.firstMs) {
        if (active_.then && active_.thenMs) {
          second_ = true;
          stageSince_ = now;
          wear(active_.then);
        } else {
          rest(now);
        }
      } else if (second_ && e >= active_.thenMs) {
        rest(now);
      }
      break;
    }
    case Mood::Idle:
      if (quiet >= p_.sleepAfterMs) {
        sleep(now);
      } else if (quiet >= p_.drowsyAfterMs) {
        enter(Mood::Drowsy, now);
        glanceAt_ = now;
        wear(&expressions::kSleepy, 700);
      } else {
        updateIdle(now);
      }
      break;
    case Mood::Drowsy:
      if (quiet >= p_.sleepAfterMs)
        sleep(now);
      else if (quiet < p_.drowsyAfterMs)
        rest(now);
      break;
    case Mood::Asleep: break;
  }
  updateGaze(now);
}

}  // namespace nudgling
