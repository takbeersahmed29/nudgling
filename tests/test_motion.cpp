// SPDX-License-Identifier: MIT
#include "check.h"
#include "motion_sim.h"
using namespace nudgling;

namespace {
struct Probe {
  MotionDetector d;
  int n[6] = {};
  explicit Probe(const MotionConfig& c = MotionConfig()) : d(c) {}
  void onSample(uint32_t now, const Accel& a) {
    d.update(now, a);
    for (MotionEvent e = d.poll(); e != MotionEvent::None; e = d.poll()) ++n[int(e)];
  }
  int count(MotionEvent e) const { return n[int(e)]; }
  int total() const { return n[1] + n[2] + n[3] + n[4] + n[5]; }
};
using Rig = sim::Rig<Probe>;
}  // namespace

TEST("motion: a still pet produces no events for ten minutes") {
  Probe p;
  Rig r(p);
  r.still(600000);
  CHECK(p.total() == 0);
  CHECK(!p.d.held());
  CHECK(p.d.intensity() < 0.02f);
}

TEST("motion: single tap is reported once, after the double-tap window") {
  Probe p;
  Rig r(p);
  r.still(2000);
  p.d.onTapHint(r.now);
  r.still(200);
  CHECK(p.count(MotionEvent::Tap) == 0);
  r.still(300);
  CHECK(p.count(MotionEvent::Tap) == 1);
  CHECK(p.total() == 1);
}

TEST("motion: two quick taps become one double tap") {
  Probe p;
  Rig r(p);
  r.still(2000);
  p.d.onTapHint(r.now);
  r.still(180);
  p.d.onTapHint(r.now);
  r.still(1000);
  CHECK(p.count(MotionEvent::DoubleTap) == 1);
  CHECK(p.count(MotionEvent::Tap) == 0);
}

TEST("motion: two slow taps stay two taps") {
  Probe p;
  Rig r(p);
  r.still(2000);
  p.d.onTapHint(r.now);
  r.still(700);
  p.d.onTapHint(r.now);
  r.still(1000);
  CHECK(p.count(MotionEvent::Tap) == 2);
  CHECK(p.count(MotionEvent::DoubleTap) == 0);
}

TEST("motion: ringing after a tap is debounced") {
  Probe p;
  Rig r(p);
  r.still(2000);
  for (int i = 0; i < 5; ++i) {
    p.d.onTapHint(r.now);
    r.still(10);
  }
  r.still(1000);
  CHECK(p.count(MotionEvent::Tap) == 1);
  CHECK(p.count(MotionEvent::DoubleTap) == 0);
}

TEST("motion: software taps work without a click engine") {
  MotionConfig c;
  c.softwareTap = true;
  Probe p(c);
  Rig r(p);
  r.still(2000);
  r.spike(1.2f);
  r.still(1000);
  CHECK(p.count(MotionEvent::Tap) == 1);
  r.spike(1.2f);
  r.still(150);
  r.spike(1.2f);
  r.still(1000);
  CHECK(p.count(MotionEvent::DoubleTap) == 1);
  CHECK(p.count(MotionEvent::PickUp) == 0);
}

TEST("motion: shake is detected along any axis") {
  const float dirs[4][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.58f, 0.58f, 0.58f}};
  for (const auto& d : dirs) {
    Probe p;
    Rig r(p);
    r.still(2000);
    r.shake(900, 1.8f, 5, d[0], d[1], d[2]);
    CHECK(p.count(MotionEvent::Shake) >= 1);
  }
}

TEST("motion: shake cooldown limits the event rate") {
  Probe p;
  Rig r(p);
  r.still(2000);
  r.shake(5000, 1.8f, 5);
  CHECK(p.count(MotionEvent::Shake) >= 4);
  CHECK(p.count(MotionEvent::Shake) <= 8);
}

TEST("motion: shaking does not also report taps") {
  Probe p;
  Rig r(p);
  r.still(2000);
  for (int i = 0; i < 20; ++i) {
    r.shake(100, 1.8f, 5);
    p.d.onTapHint(r.now);  // the click engine fires constantly during a shake
  }
  r.still(1500);
  CHECK(p.count(MotionEvent::Shake) >= 1);
  CHECK(p.count(MotionEvent::DoubleTap) == 0);
  CHECK(p.count(MotionEvent::Tap) <= 1);
}

TEST("motion: gentle rocking is not a shake") {
  Probe p;
  Rig r(p);
  r.still(2000);
  r.shake(4000, 0.4f, 2);
  CHECK(p.count(MotionEvent::Shake) == 0);
}

TEST("motion: pick up then put down") {
  Probe p;
  Rig r(p);
  r.still(3000);
  r.turnTo({0.3f, 0.9f, 0.3f}, 500, 0.1f);
  r.hold(2000);
  CHECK(p.count(MotionEvent::PickUp) == 1);
  CHECK(p.d.held());
  r.turnTo({0, 1, 0}, 500, 0.05f);
  r.still(2500);
  CHECK(p.count(MotionEvent::PutDown) == 1);
  CHECK(!p.d.held());
}

TEST("motion: a slow, steady lift is still a pick up") {
  Probe p;
  Rig r(p);
  r.still(3000);
  r.turnTo({0.5f, 0.86f, 0}, 1500, 0.0f);
  r.still(500);
  CHECK(p.count(MotionEvent::PickUp) == 1);
}

TEST("motion: desk bumps are not pick ups") {
  Probe p;
  Rig r(p);
  r.still(3000);
  for (int i = 0; i < 10; ++i) {
    r.shake(40, 0.25f, 25, 0, 1, 0);
    r.still(2000);
  }
  CHECK(p.count(MotionEvent::PickUp) == 0);
}

TEST("motion: orientation is found and does not flicker between states") {
  Probe p;
  Rig r(p);
  r.still(1000);
  CHECK(p.d.orientation() == Orientation::Upright);
  r.turnTo({0, -1, 0}, 600, 0);
  r.still(2000);
  CHECK(p.d.orientation() == Orientation::UpsideDown);
  r.turnTo({1, 0, 0}, 600, 0);
  r.still(2000);
  CHECK(p.d.orientation() == Orientation::LeftSide);
  // Hold exactly between two orientations: noise must not make it switch back and forth.
  r.turnTo({0.707f, 0.707f, 0}, 600, 0);
  r.still(1500);
  const Orientation o = p.d.orientation();
  for (int i = 0; i < 500; ++i) {
    r.still(10);
    if (p.d.orientation() != o) {
      CHECK(!"orientation flickered");
      break;
    }
  }
  CHECK(true);
}

TEST("motion: tilt points downhill") {
  Probe p;
  Rig r(p);
  r.turnTo({-0.5f, 0.866f, 0}, 400, 0);  // tipped to the right
  r.still(2000);
  CHECK_NEAR(p.d.tiltX(), 0.5, 0.05);
  r.turnTo({0, 0.866f, -0.5f}, 400, 0);  // tipped forwards
  r.still(2000);
  CHECK_NEAR(p.d.tiltY(), 0.5, 0.05);
}

TEST("motion: thresholds are configurable") {
  MotionConfig c;
  c.shakeG = 0.2f;
  Probe p(c);
  Rig r(p);
  r.still(2000);
  r.shake(2500, 0.5f, 3);
  CHECK(p.count(MotionEvent::Shake) >= 1);
}

TEST("motion: event queue drops the oldest instead of overflowing") {
  MotionDetector d;
  uint32_t now = 1000;
  d.update(now, {0, 1, 0});
  for (int i = 0; i < 40; ++i) {
    now += 500;
    d.onTapHint(now);
    d.update(now + 400, {0, 1, 0});
  }
  int n = 0;
  while (d.poll() != MotionEvent::None) ++n;
  CHECK(n == 8);
}

TEST("mounting: axes can be swapped, reversed and levelled") {
  Mounting m;
  CHECK(m.valid());
  Accel a = m.apply({0.1f, 0.2f, 0.3f});
  CHECK_NEAR(a.x, 0.1, 1e-6);
  CHECK_NEAR(a.z, 0.3, 1e-6);
  m.right = -2;
  m.up = 1;
  a = m.apply({0.1f, 0.2f, 0.3f});
  CHECK(m.valid());
  CHECK_NEAR(a.x, -0.2, 1e-6);
  CHECK_NEAR(a.y, 0.1, 1e-6);
  m.up = 2;
  CHECK(!m.valid());  // Y used twice

  Mounting enclosure;  // the values in examples/NudglingPet/config.h: chip facing the back
  enclosure.right = -1;
  enclosure.towardsUser = -3;
  a = enclosure.apply({0.3f, 1.0f, -0.2f});
  CHECK_NEAR(a.x, -0.3, 1e-6);
  CHECK_NEAR(a.y, 1.0, 1e-6);
  CHECK_NEAR(a.z, 0.2, 1e-6);

  Mounting lean;
  lean.faceLeanDeg = 10;
  a = lean.apply({0, cosf(0.1745329f), sinf(0.1745329f)});  // leaning back 10 degrees at rest
  CHECK_NEAR(a.y, 1, 1e-4);
  CHECK_NEAR(a.z, 0, 1e-4);
}

TEST("battery: percentage is monotonic and bounded") {
  int last = -1;
  for (int mv = 2500; mv < 4500; mv += 5) {
    const int p = batteryPercent(mv);
    CHECK(p >= last && p >= 0 && p <= 100);
    last = p;
  }
  CHECK(batteryPercent(3000) == 0 && batteryPercent(4200) == 100);
  CHECK(batteryPercent(3800) == 45);
}
