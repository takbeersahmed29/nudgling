// SPDX-License-Identifier: MIT
#include "Eyes.h"

#include <math.h>

namespace nudgling {

namespace {
// Blink timing at slowness 1. Closing is quicker than opening, as in people.
constexpr float kCloseMs = 70, kHoldMs = 30, kOpenMs = 130;
// Longest step the animation will take at once. Hides pauses such as light sleep.
constexpr uint32_t kMaxStepMs = 100;

// sin() for angle = index * 2*pi / 64. The ESP32-C3 has no FPU, so sinf() is slow there.
float sin64(int i) {
  static const float q[17] = {0.0f,      0.098017f, 0.195090f, 0.290285f, 0.382683f, 0.471397f,
                              0.555570f, 0.634393f, 0.707107f, 0.773010f, 0.831470f, 0.881921f,
                              0.923880f, 0.956940f, 0.980785f, 0.995185f, 1.0f};
  i &= 63;
  if (i < 16) return q[i];
  if (i < 32) return q[32 - i];
  if (i < 48) return -q[i - 32];
  return -q[64 - i];
}
float cos64(int i) { return sin64(i + 16); }
}  // namespace

void EyeConfig::sanitize() {
  width = clampT(width, 6.0f, 60.0f);
  height = clampT(height, 4.0f, 64.0f);
  spacing = clampT(spacing, 0.0f, 60.0f);
  radius = clampT(radius, 0.0f, 32.0f);
  speed = clampT(speed, 0.1f, 5.0f);
  gazeRangeX = clampT(gazeRangeX, 0.0f, 40.0f);
  gazeRangeY = clampT(gazeRangeY, 0.0f, 24.0f);
  transitionMs = clampT<uint16_t>(transitionMs, 1, 5000);
  gazeSettleMs = clampT<uint16_t>(gazeSettleMs, 1, 2000);
  blinkMinMs = clampT<uint16_t>(blinkMinMs, 300, 60000);
  if (blinkMaxMs < blinkMinMs) blinkMaxMs = blinkMinMs;
  if (doubleBlinkPct > 100) doubleBlinkPct = 100;
}

EyeAnimator::EyeAnimator(const EyeConfig& cfg, uint32_t seed) : cfg_(cfg), rng_(seed), expr_(expressions::kNeutral) {
  cfg_.sanitize();
  cur_[0] = from_[0] = expr_.left;
  cur_[1] = from_[1] = expr_.right;
  scheduleBlink();
}

void EyeAnimator::setConfig(const EyeConfig& cfg) {
  cfg_ = cfg;
  cfg_.sanitize();
}

void EyeAnimator::setExpression(const Expression& e, uint16_t durationMs) {
  from_[0] = cur_[0];
  from_[1] = cur_[1];
  expr_ = e;
  transitionStart_ = t_;
  transitionMs_ = durationMs ? durationMs : 1;
}

void EyeAnimator::lookAt(float x, float y, Eye eye) {
  x = clampT(x, -1.0f, 1.0f);
  y = clampT(y, -1.0f, 1.0f);
  for (int i = 0; i < 2; ++i)
    if (eye == Eye::Both || int(eye) == i) {
      gaze_[i].tx = x;
      gaze_[i].ty = y;
    }
}

void EyeAnimator::blink(Eye eye, float slowness) {
  for (int i = 0; i < 2; ++i)
    if ((eye == Eye::Both || int(eye) == i) && !blink_[i].active) {
      blink_[i].active = true;
      blink_[i].start = t_;
      blink_[i].slowness = clampT(slowness, 0.3f, 10.0f);
    }
}

void EyeAnimator::scheduleBlink() {
  const float rate = expr_.blinkRate > 0.05f ? expr_.blinkRate : 0.05f;
  const float ms = float(rng_.range(uint32_t(cfg_.blinkMinMs), uint32_t(cfg_.blinkMaxMs)));
  nextBlink_ = t_ + uint32_t(ms * blinkScale_ / rate);
}

void EyeAnimator::updateBlink(int i) {
  Blink& b = blink_[i];
  if (!b.active) {
    open_[i] = 1;
    return;
  }
  float e = float(elapsed(t_, b.start)) / b.slowness;
  if (e < kCloseMs) {
    open_[i] = 1 - easeInOut(e / kCloseMs);
  } else if (e < kCloseMs + kHoldMs) {
    open_[i] = 0;
  } else if (e < kCloseMs + kHoldMs + kOpenMs) {
    open_[i] = easeInOut((e - kCloseMs - kHoldMs) / kOpenMs);
  } else {
    open_[i] = 1;
    b.active = false;
  }
}

void EyeAnimator::update(uint32_t nowMs) {
  if (!started_) {
    started_ = true;
    lastMs_ = nowMs;
  }
  uint32_t dt = elapsed(nowMs, lastMs_);
  lastMs_ = nowMs;
  if (dt > kMaxStepMs) dt = kMaxStepMs;
  clock_ += float(dt) * cfg_.speed;
  const uint32_t step = uint32_t(clock_);
  clock_ -= float(step);
  t_ += step;

  // Expression morph.
  styleSquash_ = 1;
  if (transitionMs_) {
    const uint32_t e = elapsed(t_, transitionStart_);
    const float p = e >= transitionMs_ ? 1.0f : float(e) / float(transitionMs_);
    const float k = easeInOut(p);
    const EyeShape* to[2] = {&expr_.left, &expr_.right};
    for (int i = 0; i < 2; ++i) {
      const float* a = &from_[i].width;
      const float* b = &to[i]->width;
      float* c = &cur_[i].width;
      for (int f = 0; f < EyeShape::kFields; ++f) c[f] = lerpf_(a[f], b[f], k);
    }
    // A solid eye cannot morph into a spiral, so squash shut and swap at the midpoint.
    if (style_ != expr_.style) {
      styleSquash_ = 1 - 2 * p;
      if (p >= 0.5f) style_ = expr_.style;
    }
    if (styleSquash_ < 0) styleSquash_ = 0;
    if (p >= 1) transitionMs_ = 0;
  }

  // Gaze: exponential approach, independent of frame rate.
  const float a = 1.0f - expf(-float(step) / float(cfg_.gazeSettleMs));
  for (Gaze& g : gaze_) {
    g.x += (g.tx - g.x) * a;
    g.y += (g.ty - g.y) * a;
  }

  // Blinking.
  if (int32_t(t_ - nextBlink_) >= 0) {
    if (autoBlink_ && expr_.blinkRate > 0) {
      blink();
      if (rng_.range(uint32_t(0), uint32_t(99)) < cfg_.doubleBlinkPct)
        nextBlink_ = t_ + 320;
      else
        scheduleBlink();
    } else {
      scheduleBlink();
    }
  }
  updateBlink(0);
  updateBlink(1);

  jitterX_ = expr_.tremble > 0 ? rng_.range(-expr_.tremble, expr_.tremble) : 0;
  jitterY_ = expr_.tremble > 0 ? rng_.range(-expr_.tremble, expr_.tremble) : 0;
}

void EyeAnimator::draw(Canvas& c) const {
  drawEye(c, 0);
  drawEye(c, 1);
  if (expr_.snore && !transitioning()) {
    // Three Zs drift up and to the right, one after another.
    for (int k = 0; k < 3; ++k) {
      const uint32_t phase = (t_ + uint32_t(k) * 900u) % 2700u;
      const float p = float(phase) / 2700.0f;
      c.letterZ(98 + int(p * 16) + k, 30 - int(p * 26), 4 + int(p * 5));
    }
  }
}

void EyeAnimator::drawEye(Canvas& c, int i) const {
  const EyeShape& s = cur_[i];
  const Gaze& g = gaze_[i];
  const float side = i == 0 ? -1.0f : 1.0f;  // which way is "outward"

  float w = cfg_.width * s.width;
  float h = cfg_.height * s.height;
  // The eye nearer to the gaze target grows a little, which reads as the head turning.
  h *= 1.0f + 0.10f * g.x * side;

  float cx = Canvas::kWidth / 2.0f + side * (cfg_.spacing / 2 + cfg_.width / 2 + s.outward);
  float cy = Canvas::kHeight / 2.0f + s.down;
  cx += g.x * cfg_.gazeRangeX + jitterX_;
  cy += g.y * cfg_.gazeRangeY + jitterY_;
  if (expr_.bounce != 0 && expr_.bouncePeriodMs) {
    const int phase = int((t_ % expr_.bouncePeriodMs) * 64u / expr_.bouncePeriodMs);
    cy += expr_.bounce * sin64(phase);
  }
  // Keep the whole eye on screen where it fits.
  if (w < Canvas::kWidth) cx = clampT(cx, w / 2, Canvas::kWidth - w / 2);
  if (h < Canvas::kHeight) cy = clampT(cy, h / 2, Canvas::kHeight - h / 2);

  const float open = open_[i] * styleSquash_ * (1.0f - 0.75f * squint_);
  h *= open;
  if (h < 2) h = 2;  // closed lids stay visible as a line
  if (w < 2) w = 2;

  if (style_ == EyeStyle::Spiral && h > 6) {
    drawSpiral(c, cx, cy, w / 2, h / 2, i == 1);
    return;
  }

  float r = cfg_.radius * s.radius;
  if (r > w / 2) r = w / 2;
  if (r > h / 2) r = h / 2;

  const float left = cx - w / 2, top = cy - h / 2, bottom = cy + h / 2;
  const int x0 = int(floorf(left + 0.5f)), x1 = int(floorf(left + w - 0.5f));
  for (int x = x0; x <= x1; ++x) {
    const float px = float(x) + 0.5f - left;  // pixel centre, 0..w
    const float u = clampT(px / w, 0.0f, 1.0f);
    // Rounded corners.
    const float edge = px < w - px ? px : w - px;
    float inset = 0;
    if (edge < r) {
      const float d = r - edge;
      inset = r - sqrtf(r * r - d * d);
    }
    // Lids. `inner` runs 0 at the ear side to 1 at the nose side.
    const float inner = i == 0 ? u : 1 - u;
    const float arc = 4 * u * (1 - u);
    const float topLid = lerpf_(s.topOuter, s.topInner, inner) + s.topArc * arc;
    const float botLid = lerpf_(s.bottomOuter, s.bottomInner, inner) + s.bottomArc * arc;
    const float cutTop = topLid * h > inset ? topLid * h : inset;
    const float cutBottom = botLid * h > inset ? botLid * h : inset;
    const int y0 = int(floorf(top + cutTop + 0.5f));
    int y1 = int(floorf(bottom - cutBottom - 0.5f));
    if (y1 < y0 && inset < h / 2 - 0.5f && h <= 4) y1 = y0;  // never lose a closed lid
    c.column(x, y0, y1);
  }
}

void EyeAnimator::drawSpiral(Canvas& c, float cx, float cy, float rx, float ry, bool mirror) const {
  constexpr int kSteps = 168;     // 2.6 turns
  const int spin = int(t_ / 14);  // about one turn per second
  for (int n = 6; n < kSteps; ++n) {
    const float f = float(n) / float(kSteps);
    const int a = n - spin;
    const float dx = cos64(a) * f * (rx - 1.5f);
    const float dy = sin64(a) * f * (ry - 1.5f);
    c.dot(int(floorf(cx + (mirror ? -dx : dx))) - 1, int(floorf(cy + dy)) - 1, 3);
  }
}

}  // namespace nudgling
