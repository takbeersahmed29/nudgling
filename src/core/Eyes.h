// The eye animation engine. Depends only on Canvas, so it can be used without the rest of
// Nudgling. SPDX-License-Identifier: MIT
#pragma once
#include "Canvas.h"
#include "Expression.h"
#include "Util.h"

namespace nudgling {

enum class Eye : uint8_t { Left = 0, Right = 1, Both = 2 };

/// Geometry and timing. "Left" is the left side of the screen as you look at it.
struct EyeConfig {
  float width = 36;             ///< eye width, pixels
  float height = 36;            ///< eye height, pixels
  float spacing = 12;           ///< gap between the eyes, pixels
  float radius = 9;             ///< corner radius, pixels
  float speed = 1.0f;           ///< 1 = normal, 2 = everything twice as fast
  float gazeRangeX = 15;        ///< furthest horizontal travel, pixels
  float gazeRangeY = 10;        ///< furthest vertical travel, pixels
  uint16_t transitionMs = 220;  ///< default time to change expression
  uint16_t gazeSettleMs = 90;   ///< time constant of eye movement
  uint16_t blinkMinMs = 2200;   ///< shortest time between automatic blinks
  uint16_t blinkMaxMs = 6500;   ///< longest time between automatic blinks
  uint8_t doubleBlinkPct = 15;  ///< chance that a blink is followed by a second one

  /// Clamps every field to a drawable value. EyeAnimator calls this for you.
  void sanitize();
};

class EyeAnimator {
 public:
  explicit EyeAnimator(const EyeConfig& cfg = EyeConfig(), uint32_t seed = 1);

  void setConfig(const EyeConfig& cfg);
  const EyeConfig& config() const { return cfg_; }

  /// Morphs to an expression. The expression is copied, so a temporary is fine. Calling this
  /// in the middle of a transition starts from the shape currently on screen.
  void setExpression(const Expression& e) { setExpression(e, cfg_.transitionMs); }
  void setExpression(const Expression& e, uint16_t durationMs);
  const Expression& expression() const { return expr_; }
  bool transitioning() const { return transitionMs_ != 0; }

  /// Gaze target, -1..1 on each axis. +x is screen right, +y is screen down.
  void lookAt(float x, float y, Eye eye = Eye::Both);
  float gazeX(Eye eye) const { return gaze_[eye == Eye::Right].x; }
  float gazeY(Eye eye) const { return gaze_[eye == Eye::Right].y; }

  /// Closes and reopens one or both eyes. `slowness` stretches it: 1 = natural, 3 = theatrical.
  void blink(Eye eye = Eye::Both, float slowness = 1.0f);
  void setAutoBlink(bool on) { autoBlink_ = on; }
  /// Multiplies the time between automatic blinks.
  void setBlinkIntervalScale(float s) { blinkScale_ = clampT(s, 0.1f, 10.0f); }
  /// Narrows the eyes on top of any expression, 0..1.
  void setSquint(float amount) { squint_ = clampT(amount, 0.0f, 1.0f); }
  /// Lid position: 1 = open, 0 = closed by a blink.
  float openness(Eye eye) const { return open_[eye == Eye::Right]; }

  /// Advances the animation to `nowMs` (any monotonic millisecond clock). Never blocks.
  void update(uint32_t nowMs);
  /// Draws the current frame. Does not clear the canvas first.
  void draw(Canvas& c) const;

  const EyeShape& shape(Eye eye) const { return cur_[eye == Eye::Right]; }

 private:
  struct Gaze {
    float x = 0, y = 0, tx = 0, ty = 0;
  };
  struct Blink {
    bool active = false;
    uint32_t start = 0;
    float slowness = 1;
  };
  void scheduleBlink();
  void updateBlink(int i);
  void drawEye(Canvas& c, int i) const;
  void drawSpiral(Canvas& c, float cx, float cy, float rx, float ry, bool mirror) const;

  EyeConfig cfg_;
  Rng rng_;
  Expression expr_;
  EyeShape from_[2], cur_[2];
  EyeStyle style_ = EyeStyle::Solid;
  float styleSquash_ = 1.0f;
  Gaze gaze_[2];
  Blink blink_[2];
  float open_[2] = {1, 1};
  float blinkScale_ = 1.0f;
  float squint_ = 0.0f;
  float jitterX_ = 0, jitterY_ = 0;
  uint32_t lastMs_ = 0;
  float clock_ = 0;  // sub-millisecond remainder of the scaled clock
  uint32_t t_ = 0;   // animation time, scaled by cfg_.speed
  uint32_t transitionStart_ = 0;
  uint32_t transitionMs_ = 0;
  uint32_t nextBlink_ = 0;
  bool autoBlink_ = true;
  bool started_ = false;
};

}  // namespace nudgling
