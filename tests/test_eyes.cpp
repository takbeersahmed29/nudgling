// SPDX-License-Identifier: MIT
#include "NudglingCore.h"
#include "check.h"
using namespace nudgling;

namespace {
void run(EyeAnimator& e, uint32_t& now, uint32_t ms, uint32_t step = 10) {
  for (uint32_t t = 0; t < ms; t += step) e.update(now += step);
}
int lit(const EyeAnimator& e) {
  Canvas c;
  e.draw(c);
  return c.litPixels();
}
struct Box {
  int x0 = 999, y0 = 999, x1 = -1, y1 = -1;
};
Box bounds(const Canvas& c, int from, int to) {
  Box b;
  for (int x = from; x < to; ++x)
    for (int y = 0; y < Canvas::kHeight; ++y)
      if (c.get(x, y)) {
        b.x0 = x < b.x0 ? x : b.x0;
        b.x1 = x > b.x1 ? x : b.x1;
        b.y0 = y < b.y0 ? y : b.y0;
        b.y1 = y > b.y1 ? y : b.y1;
      }
  return b;
}
}  // namespace

TEST("canvas: column matches per-pixel drawing for every span") {
  for (int y0 = -9; y0 < 70; ++y0)
    for (int y1 = y0; y1 < 73; ++y1) {
      Canvas a, b;
      a.column(5, y0, y1);
      for (int y = y0; y <= y1; ++y) b.set(5, y);
      if (memcmp(a.data(), b.data(), Canvas::kBytes) != 0) {
        CHECK(!"column differs");
        return;
      }
    }
  CHECK(true);
}

TEST("canvas: out-of-range drawing is ignored") {
  Canvas c;
  c.set(-1, 0);
  c.set(128, 0);
  c.set(0, 64);
  c.column(-1, 0, 63);
  c.column(128, 0, 63);
  c.column(3, 20, 10);
  CHECK(c.litPixels() == 0);
}

TEST("eyes: neutral eyes have the configured size and position") {
  EyeConfig cfg;
  EyeAnimator e(cfg);
  e.setAutoBlink(false);
  uint32_t now = 0;
  run(e, now, 100);
  Canvas c;
  e.draw(c);
  const Box l = bounds(c, 0, 64), r = bounds(c, 64, 128);
  CHECK(l.x1 - l.x0 + 1 == 36);
  CHECK(l.y1 - l.y0 + 1 == 36);
  CHECK(r.x0 - l.x1 - 1 == 12);
  CHECK(l.x0 + r.x1 == 127);  // mirror symmetric about the centre
}

TEST("eyes: transition takes exactly the requested time and does not overshoot") {
  EyeAnimator e;
  e.setAutoBlink(false);
  uint32_t now = 0;
  run(e, now, 50);
  e.setExpression(expressions::kSad, 300);
  float last = e.shape(Eye::Left).topOuter;
  for (int t = 10; t <= 290; t += 10) {
    e.update(now += 10);
    const float v = e.shape(Eye::Left).topOuter;
    CHECK(v >= last && v <= expressions::kSad.left.topOuter);
    last = v;
    CHECK(e.transitioning());
  }
  e.update(now += 10);
  CHECK(!e.transitioning());
  CHECK_NEAR(e.shape(Eye::Left).topOuter, expressions::kSad.left.topOuter, 1e-6);
}

TEST("eyes: changing expression mid-transition does not jump") {
  EyeAnimator e;
  e.setAutoBlink(false);
  uint32_t now = 0;
  run(e, now, 50);
  e.setExpression(expressions::kSurprised, 200);
  run(e, now, 100);
  const float before = e.shape(Eye::Left).height;
  e.setExpression(expressions::kSleepy, 200);
  e.update(now += 1);
  CHECK_NEAR(e.shape(Eye::Left).height, before, 0.01);
}

TEST("eyes: speed scales animation time") {
  EyeConfig cfg;
  cfg.speed = 2;
  EyeAnimator e(cfg);
  uint32_t now = 0;
  run(e, now, 50);
  e.setExpression(expressions::kHappy, 400);
  run(e, now, 190);
  CHECK(e.transitioning());
  run(e, now, 20);
  CHECK(!e.transitioning());
}

TEST("eyes: result does not depend on frame rate") {
  EyeAnimator a, b;
  uint32_t na = 0, nb = 0;
  a.update(0);
  b.update(0);
  a.setExpression(expressions::kAngry, 500);
  b.setExpression(expressions::kAngry, 500);
  a.lookAt(1, 0);
  b.lookAt(1, 0);
  run(a, na, 300, 5);
  run(b, nb, 300, 50);
  CHECK_NEAR(a.shape(Eye::Left).topInner, b.shape(Eye::Left).topInner, 1e-4);
  CHECK_NEAR(a.gazeX(Eye::Left), b.gazeX(Eye::Left), 1e-3);
}

TEST("eyes: blink closes, reopens and returns to the same picture") {
  EyeAnimator e;
  e.setAutoBlink(false);
  uint32_t now = 0;
  run(e, now, 100);
  const int open = lit(e);
  e.blink();
  run(e, now, 80);
  CHECK(e.openness(Eye::Left) < 0.05f);
  CHECK(lit(e) < open / 8);
  CHECK(lit(e) > 0);  // a closed eye is still a visible line
  run(e, now, 200);
  CHECK(e.openness(Eye::Left) == 1.0f);
  CHECK(lit(e) == open);
}

TEST("eyes: one eye can wink and look around on its own") {
  EyeAnimator e;
  e.setAutoBlink(false);
  uint32_t now = 0;
  run(e, now, 100);
  e.blink(Eye::Right);
  e.lookAt(-1, 0, Eye::Left);
  run(e, now, 80);
  CHECK(e.openness(Eye::Left) == 1.0f);
  CHECK(e.openness(Eye::Right) < 0.05f);
  run(e, now, 1000);
  CHECK_NEAR(e.gazeX(Eye::Left), -1, 0.01);
  CHECK_NEAR(e.gazeX(Eye::Right), 0, 0.01);
}

TEST("eyes: automatic blinks are randomised within the configured interval") {
  EyeConfig cfg;
  cfg.blinkMinMs = 1000;
  cfg.blinkMaxMs = 3000;
  cfg.doubleBlinkPct = 0;
  EyeAnimator e(cfg, 7);
  uint32_t now = 0, lastBlink = 0;
  int blinks = 0;
  uint32_t shortest = 99999, longest = 0;
  bool wasOpen = true;
  for (int i = 0; i < 30000; ++i) {
    e.update(now += 5);
    const bool isOpen = e.openness(Eye::Left) > 0.5f;
    if (wasOpen && !isOpen) {
      if (blinks++) {
        const uint32_t gap = now - lastBlink;
        shortest = gap < shortest ? gap : shortest;
        longest = gap > longest ? gap : longest;
      }
      lastBlink = now;
    }
    wasOpen = isOpen;
  }
  CHECK(blinks > 50 && blinks < 150);
  CHECK(shortest >= 990 && longest <= 3010);
  CHECK(longest - shortest > 1000);
}

TEST("eyes: expressions with blinkRate 0 never blink on their own") {
  EyeAnimator e;
  uint32_t now = 0;
  e.setExpression(expressions::kSurprised, 10);
  bool closed = false;
  for (int i = 0; i < 6000; ++i) {
    e.update(now += 10);
    if (e.openness(Eye::Left) < 1) closed = true;
  }
  CHECK(!closed);
}

TEST("eyes: every expression is visible, distinct and stays on screen at any gaze") {
  std::vector<Canvas> seen;
  for (int k = 0; k < expressions::kCount; ++k) {
    const Expression* x = expressions::kAll[k];
    for (float gx = -1; gx <= 1; gx += 1)
      for (float gy = -1; gy <= 1; gy += 1) {
        EyeAnimator e;
        e.setAutoBlink(false);
        uint32_t now = 0;
        run(e, now, 20);
        e.setExpression(*x, 50);
        e.lookAt(gx, gy);
        run(e, now, 1500);
        Canvas c;
        e.draw(c);
        const Box l = bounds(c, 0, 128);
        CHECK(c.litPixels() > 60);
        CHECK(l.x1 - l.x0 > 50);  // two eyes, not one squashed against the edge
        if (gx == 0 && gy == 0) {
          for (const Canvas& s : seen) CHECK(memcmp(s.data(), c.data(), Canvas::kBytes) != 0);
          seen.push_back(c);
        }
      }
  }
  CHECK(int(seen.size()) == expressions::kCount);
  CHECK(expressions::kCount >= 12);
}

TEST("eyes: solid to spiral swaps while the eyes are shut") {
  EyeAnimator e;
  e.setAutoBlink(false);
  uint32_t now = 0;
  run(e, now, 100);
  e.setExpression(expressions::kDizzy, 200);
  int least = 99999;
  for (int i = 0; i < 20; ++i) {
    e.update(now += 10);
    const int n = lit(e);
    least = n < least ? n : least;
  }
  CHECK(least < 260);
}

TEST("eyes: config is clamped to drawable values") {
  EyeConfig c;
  c.width = -5;
  c.height = 900;
  c.speed = 0;
  c.blinkMinMs = 5000;
  c.blinkMaxMs = 100;
  c.doubleBlinkPct = 200;
  c.sanitize();
  CHECK(c.width >= 6 && c.height <= 64 && c.speed > 0);
  CHECK(c.blinkMaxMs >= c.blinkMinMs && c.doubleBlinkPct == 100);
  EyeAnimator e(c);
  uint32_t now = 0;
  run(e, now, 5000);
  CHECK(lit(e) >= 0);
}

TEST("eyes: animation survives millis() rollover and long pauses") {
  EyeAnimator e;
  uint32_t now = 0xFFFFFF00u;
  e.update(now);
  e.setExpression(expressions::kHappy, 400);
  run(e, now, 1000);
  CHECK(now < 2000);  // it wrapped
  CHECK(!e.transitioning());
  e.setExpression(expressions::kSad, 500);
  e.update(now += 3600000);  // an hour asleep must not finish the transition instantly
  CHECK(e.transitioning());
}

TEST("expressions: lookup by name") {
  CHECK(expressions::find("happy") == &expressions::kHappy);
  CHECK(expressions::find("nope") == nullptr);
  CHECK(expressions::find(nullptr) == nullptr);
}

TEST("rate gate: steady period, no bursts after a stall") {
  RateGate g(25);
  int fired = 0;
  for (uint32_t t = 0; t < 1000; ++t) fired += g.due(t);
  CHECK(fired == 40);
  CHECK(g.due(5000));
  CHECK(!g.due(5001));
  CHECK(g.remaining(5010) == 15);
}
