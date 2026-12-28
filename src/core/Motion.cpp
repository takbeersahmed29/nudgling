// SPDX-License-Identifier: MIT
#include "Motion.h"

#include <math.h>

namespace nudgling {

namespace {
float dot(const Accel& a, const Accel& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float norm(const Accel& a) { return sqrtf(dot(a, a)); }
Accel sub(const Accel& a, const Accel& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
float mix(uint32_t dt, uint16_t tau) { return float(dt) / (float(dt) + float(tau)); }
}  // namespace

const char* toString(MotionEvent e) {
  switch (e) {
    case MotionEvent::None: return "none";
    case MotionEvent::Tap: return "tap";
    case MotionEvent::DoubleTap: return "double tap";
    case MotionEvent::Shake: return "shake";
    case MotionEvent::PickUp: return "pick up";
    case MotionEvent::PutDown: return "put down";
  }
  return "?";
}

const char* toString(Orientation o) {
  switch (o) {
    case Orientation::Upright: return "upright";
    case Orientation::UpsideDown: return "upside down";
    case Orientation::LeftSide: return "left side";
    case Orientation::RightSide: return "right side";
    case Orientation::FaceUp: return "face up";
    case Orientation::FaceDown: return "face down";
  }
  return "?";
}

void MotionConfig::sanitize() {
  gravityTauMs = clampT<uint16_t>(gravityTauMs, 20, 5000);
  intensityTauMs = clampT<uint16_t>(intensityTauMs, 10, 5000);
  softwareTapG = clampT(softwareTapG, 0.05f, 8.0f);
  doubleTapGapMs = clampT<uint16_t>(doubleTapGapMs, 50, 2000);
  if (tapDebounceMs >= doubleTapGapMs) tapDebounceMs = uint16_t(doubleTapGapMs / 2);
  shakeG = clampT(shakeG, 0.1f, 8.0f);
  shakeReversals = clampT<uint8_t>(shakeReversals, 2, 12);
  shakeWindowMs = clampT<uint16_t>(shakeWindowMs, 100, 5000);
  restIntensity = clampT(restIntensity, 0.005f, 1.0f);
  if (pickupIntensity < restIntensity * 1.5f) pickupIntensity = restIntensity * 1.5f;
  pickupTiltDeg = clampT(pickupTiltDeg, 3.0f, 90.0f);
  // Above 1/sqrt(2) no two axes can qualify at once, so orientation has built-in hysteresis.
  orientationG = clampT(orientationG, 0.72f, 0.98f);
}

MotionDetector::MotionDetector(const MotionConfig& cfg) : cfg_(cfg) { cfg_.sanitize(); }

void MotionDetector::setConfig(const MotionConfig& cfg) {
  cfg_ = cfg;
  cfg_.sanitize();
}

void MotionDetector::reset() {
  const MotionConfig keep = cfg_;
  *this = MotionDetector(keep);
}

void MotionDetector::push(MotionEvent e) {
  if (count_ == kQueue) {  // full: drop the oldest
    head_ = uint8_t((head_ + 1) % kQueue);
    --count_;
  }
  queue_[(head_ + count_) % kQueue] = e;
  ++count_;
}

MotionEvent MotionDetector::poll() {
  if (!count_) return MotionEvent::None;
  const MotionEvent e = queue_[head_];
  head_ = uint8_t((head_ + 1) % kQueue);
  --count_;
  return e;
}

void MotionDetector::update(uint32_t now, const Accel& a) {
  if (!primed_) {
    primed_ = true;
    last_ = now;
    grav_ = prev_ = restGrav_ = a;
    restSince_ = moveSince_ = now;
    updateOrientation();
    return;
  }
  uint32_t dt = elapsed(now, last_);
  if (dt == 0) return;
  if (dt > 200) dt = 200;
  last_ = now;

  const float kg = mix(dt, cfg_.gravityTauMs);
  grav_.x += (a.x - grav_.x) * kg;
  grav_.y += (a.y - grav_.y) * kg;
  grav_.z += (a.z - grav_.z) * kg;
  const Accel lin = sub(a, grav_);
  const float mag = norm(lin);
  intensity_ += (mag - intensity_) * mix(dt, cfg_.intensityTauMs);

  const float jump = norm(sub(a, prev_));
  prev_ = a;

  finishTap(now);  // first, so that a late sample cannot let a shake swallow an older tap
  updateShake(now, lin);
  updateTap(now, jump);
  updateHeld(now);
  updateOrientation();
}

void MotionDetector::onTapHint(uint32_t now) {
  if (tapSeen_ && elapsed(now, lastTap_) < cfg_.tapDebounceMs) return;
  if (intensity_ > cfg_.tapMaxIntensity) return;  // handling or shaking
  if (shaken_ && elapsed(now, lastShake_) < cfg_.shakeCooldownMs) return;
  tapSeen_ = true;
  lastTap_ = now;
  finishTap(now);  // samples can arrive late, so the previous tap may still be waiting
  if (tapPending_) {
    tapPending_ = false;
    push(MotionEvent::DoubleTap);
  } else {
    tapPending_ = true;
    tapAt_ = now;
  }
}

void MotionDetector::updateTap(uint32_t now, float jump) {
  if (cfg_.softwareTap && jump > cfg_.softwareTapG) onTapHint(now);
}

void MotionDetector::finishTap(uint32_t now) {
  // A lone tap is only certain once the double-tap window has closed.
  if (tapPending_ && elapsed(now, tapAt_) > cfg_.doubleTapGapMs) {
    tapPending_ = false;
    push(MotionEvent::Tap);
  }
}

void MotionDetector::updateShake(uint32_t now, const Accel& lin) {
  const float mag = norm(lin);
  // Count a swing when the push is strong and points against the previous one. Comparing
  // whole vectors makes this independent of the shaking direction.
  if (mag > cfg_.shakeG && (!swinging_ || dot(lin, swing_) < 0)) {
    swinging_ = true;
    swing_ = lin;
    if (reversals_ == kReversals) {
      for (int i = 1; i < kReversals; ++i) reversal_[i - 1] = reversal_[i];
      --reversals_;
    }
    reversal_[reversals_++] = now;
  }
  // Drop swings that have left the window.
  int stale = 0;
  while (stale < reversals_ && elapsed(now, reversal_[stale]) > cfg_.shakeWindowMs) ++stale;
  if (stale) {
    for (int i = stale; i < reversals_; ++i) reversal_[i - stale] = reversal_[i];
    reversals_ = uint8_t(reversals_ - stale);
    if (!reversals_) swinging_ = false;
  }
  if (reversals_ >= cfg_.shakeReversals && (!shaken_ || elapsed(now, lastShake_) >= cfg_.shakeCooldownMs)) {
    shaken_ = true;
    lastShake_ = now;
    reversals_ = 0;
    tapPending_ = false;  // the start of a shake often looks like a tap
    push(MotionEvent::Shake);
  }
}

void MotionDetector::updateHeld(uint32_t now) {
  // Still?
  if (intensity_ < cfg_.restIntensity) {
    if (!resting_) {
      resting_ = true;
      restSince_ = now;
    }
    if (elapsed(now, restSince_) >= cfg_.restMs) {
      if (held_) {
        held_ = false;
        push(MotionEvent::PutDown);
      }
      armed_ = true;
      restGrav_ = grav_;
    }
  } else {
    resting_ = false;
  }

  // Moving?
  const float n = norm(grav_) * norm(restGrav_);
  const float cosTilt = n > 1e-3f ? dot(grav_, restGrav_) / n : 1.0f;
  const bool tilted = cosTilt < cosf(cfg_.pickupTiltDeg * 0.0174533f);
  const bool moving = intensity_ > cfg_.pickupIntensity || tilted;
  if (moving && !moving_) moveSince_ = now;
  moving_ = moving;
  if (!held_ && armed_ && moving && elapsed(now, moveSince_) >= cfg_.pickupMs) {
    held_ = true;
    armed_ = false;
    if (!everPicked_ || elapsed(now, lastPickup_) >= cfg_.pickupCooldownMs) {
      everPicked_ = true;
      lastPickup_ = now;
      push(MotionEvent::PickUp);
    }
  }
}

void MotionDetector::updateOrientation() {
  const float t = cfg_.orientationG;
  if (grav_.y > t)
    orientation_ = Orientation::Upright;
  else if (grav_.y < -t)
    orientation_ = Orientation::UpsideDown;
  else if (grav_.x > t)
    orientation_ = Orientation::LeftSide;
  else if (grav_.x < -t)
    orientation_ = Orientation::RightSide;
  else if (grav_.z > t)
    orientation_ = Orientation::FaceUp;
  else if (grav_.z < -t)
    orientation_ = Orientation::FaceDown;
}

}  // namespace nudgling
