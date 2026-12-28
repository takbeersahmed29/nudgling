// Turns accelerometer samples into physical events. SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

#include "Util.h"

namespace nudgling {

/// Acceleration in g, in the pet's own frame: +x is screen right, +y is up and +z comes out
/// of the screen towards you. At rest and upright an accelerometer reads (0, +1, 0).
struct Accel {
  float x = 0, y = 1, z = 0;
};

enum class MotionEvent : uint8_t { None, Tap, DoubleTap, Shake, PickUp, PutDown };
enum class Orientation : uint8_t { Upright, UpsideDown, LeftSide, RightSide, FaceUp, FaceDown };

const char* toString(MotionEvent e);
const char* toString(Orientation o);

struct MotionConfig {
  // Filtering
  uint16_t gravityTauMs = 250;  ///< low-pass time constant that separates gravity from motion
  uint16_t intensityTauMs = 160;

  // Tap. By default taps come from the LIS3DH click engine through onTapHint(), because a tap
  // lasts a few milliseconds and falls between samples. Set softwareTap for other sensors.
  bool softwareTap = false;
  float softwareTapG = 0.55f;     ///< sample-to-sample jump that counts as a tap
  uint16_t tapDebounceMs = 70;    ///< ignore ringing after a tap
  uint16_t doubleTapGapMs = 320;  ///< second tap must arrive within this time
  float tapMaxIntensity = 0.22f;  ///< above this the pet is being handled, not tapped

  // Shake
  float shakeG = 0.75f;            ///< swing size, g, beyond gravity
  uint8_t shakeReversals = 4;      ///< direction changes needed...
  uint16_t shakeWindowMs = 900;    ///< ...within this time
  uint16_t shakeCooldownMs = 700;  ///< quiet period before the next Shake event

  // Pick up / put down
  float restIntensity = 0.035f;   ///< below this the pet counts as still
  uint16_t restMs = 900;          ///< stillness needed before PutDown, and to arm PickUp
  float pickupIntensity = 0.09f;  ///< handling level that means "in someone's hand"
  float pickupTiltDeg = 14.0f;    ///< or: turned this far from where it was resting
  uint16_t pickupMs = 180;        ///< must last this long, which rejects desk bumps
  uint16_t pickupCooldownMs = 1500;

  // Orientation
  float orientationG = 0.80f;  ///< gravity along an axis needed to switch orientation

  void sanitize();
};

/// Feed update() at a steady rate (50 to 200 Hz) and drain events with poll().
class MotionDetector {
 public:
  explicit MotionDetector(const MotionConfig& cfg = MotionConfig());
  void setConfig(const MotionConfig& cfg);
  const MotionConfig& config() const { return cfg_; }

  void update(uint32_t nowMs, const Accel& a);
  /// Reports a tap found by the sensor hardware. Debounced and classified here.
  void onTapHint(uint32_t nowMs);
  /// Oldest pending event, or None.
  MotionEvent poll();

  /// Forget history, for example after waking from sleep.
  void reset();

  float intensity() const { return intensity_; }  ///< smoothed motion level, g
  const Accel& gravity() const { return grav_; }
  Orientation orientation() const { return orientation_; }
  bool held() const { return held_; }
  /// Downhill direction on the screen plane, -1..1. +x = tipped right, +y = tipped forwards.
  float tiltX() const { return clampT(-grav_.x, -1.0f, 1.0f); }
  float tiltY() const { return clampT(-grav_.z, -1.0f, 1.0f); }

 private:
  void push(MotionEvent e);
  void updateTap(uint32_t now, float jump);
  void finishTap(uint32_t now);
  void updateShake(uint32_t now, const Accel& lin);
  void updateHeld(uint32_t now);
  void updateOrientation();

  static constexpr int kQueue = 8;
  static constexpr int kReversals = 12;
  MotionConfig cfg_;
  MotionEvent queue_[kQueue];
  uint8_t head_ = 0, count_ = 0;

  bool primed_ = false;
  uint32_t last_ = 0;
  Accel grav_, prev_, restGrav_;
  float intensity_ = 0;
  Orientation orientation_ = Orientation::Upright;

  bool tapPending_ = false, tapSeen_ = false;
  uint32_t tapAt_ = 0, lastTap_ = 0;

  uint32_t reversal_[kReversals] = {};
  uint8_t reversals_ = 0;
  Accel swing_;  // direction of the last counted swing
  bool swinging_ = false;
  bool shaken_ = false;
  uint32_t lastShake_ = 0;

  bool held_ = false, resting_ = false, moving_ = false, everPicked_ = false;
  bool armed_ = false;
  uint32_t restSince_ = 0, moveSince_ = 0, lastPickup_ = 0;
};

}  // namespace nudgling
