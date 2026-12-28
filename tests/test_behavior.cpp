// SPDX-License-Identifier: MIT
#include "check.h"
#include "motion_sim.h"
using namespace nudgling;
using namespace nudgling::expressions;

namespace {
struct Rig {
  EyeAnimator eyes;
  Behavior b;
  uint32_t now = 1000;
  explicit Rig(const Personality& p = personalities::sunny()) : b(eyes, p, 3) { b.update(now); }
  void run(uint32_t ms, uint32_t step = 20) {
    for (uint32_t t = 0; t < ms; t += step) {
      now += step;
      b.update(now);
      eyes.update(now);
    }
  }
  bool shows(const Expression& e) const { return strcmp(eyes.expression().name, e.name) == 0; }
};
}  // namespace

TEST("behaviour: starts idle with the resting face") {
  Rig r;
  CHECK(r.b.mood() == Mood::Idle);
  CHECK(r.shows(kNeutral));
}

TEST("behaviour: pick up plays surprised, then happy, then rests") {
  Rig r;
  CHECK(r.b.handle(Event::PickUp, r.now));
  CHECK(r.shows(kSurprised));
  r.run(700);
  CHECK(r.shows(kHappy));
  CHECK(r.b.mood() == Mood::Reacting);
  r.run(2700);
  CHECK(r.b.mood() == Mood::Idle);
}

TEST("behaviour: higher priority interrupts, lower priority waits") {
  Rig r;
  CHECK(r.b.handle(Event::Tap, r.now));    // priority 2
  CHECK(r.b.handle(Event::Shake, r.now));  // priority 4
  CHECK(r.shows(kDizzy));
  CHECK(!r.b.handle(Event::Tap, r.now));
  CHECK(!r.b.handle(Event::PickUp, r.now));
  CHECK(r.shows(kDizzy));
}

TEST("behaviour: equal priority restarts the reaction") {
  Rig r;
  r.b.handle(Event::Tap, r.now);
  r.run(1500);
  CHECK(r.b.handle(Event::Tap, r.now));
  r.run(1500);
  CHECK(r.b.mood() == Mood::Reacting);
}

TEST("behaviour: cooldown suppresses repeats of the same event") {
  Rig r;
  CHECK(r.b.handle(Event::PickUp, r.now));
  r.run(2000);
  CHECK(!r.b.handle(Event::PickUp, r.now));
  r.run(3000);
  CHECK(r.b.handle(Event::PickUp, r.now));
}

TEST("behaviour: repeated shaking escalates from dizzy to annoyed to angry") {
  Rig r;
  const char* expected[] = {"dizzy", "dizzy", "annoyed", "annoyed", "angry"};
  for (const char* e : expected) {
    r.b.handle(Event::Shake, r.now);
    CHECK_STR(r.eyes.expression().name, e);
    r.run(800);
  }
}

TEST("behaviour: patience returns after the annoyance window") {
  Rig r;
  r.b.handle(Event::Shake, r.now);
  r.b.handle(Event::Shake, r.now += 800);
  r.run(13000);
  r.b.handle(Event::Shake, r.now);
  CHECK(r.shows(kDizzy));
}

TEST("behaviour: gets drowsy, falls asleep, and wakes on touch") {
  Rig r;
  r.run(59000);
  CHECK(r.b.mood() == Mood::Idle);
  r.run(2000);
  CHECK(r.b.mood() == Mood::Drowsy);
  CHECK(r.shows(kSleepy));
  r.run(30000);
  CHECK(r.b.mood() == Mood::Asleep);
  CHECK(r.shows(kSleeping));
  CHECK(!r.b.handle(Event::PutDown, r.now));
  CHECK(r.b.mood() == Mood::Asleep);
  CHECK(r.b.handle(Event::Tap, r.now));
  CHECK(r.shows(kSurprised));  // the Wake reaction, not the tap reaction
  r.run(4000);
  CHECK(r.b.mood() == Mood::Idle);
  r.run(30000);
  CHECK(r.b.mood() == Mood::Idle);  // the timer restarted
}

TEST("behaviour: attention while drowsy brings it straight back") {
  Rig r;
  r.run(62000);
  CHECK(r.b.mood() == Mood::Drowsy);
  r.b.keepAwake(r.now);
  r.run(40);
  CHECK(r.b.mood() == Mood::Idle);
}

TEST("behaviour: idle moods vary and always return to resting") {
  Rig r;
  int changes = 0, resting = 0;
  bool happy = false, curious = false;
  const char* last = r.eyes.expression().name;
  for (int i = 0; i < 20 * 60 * 50; ++i) {
    r.run(20);
    if (i % 500 == 0) r.b.keepAwake(r.now);
    const char* n = r.eyes.expression().name;
    if (strcmp(n, last) != 0) ++changes;
    if (!strcmp(n, "neutral")) ++resting;
    happy |= !strcmp(n, "happy");
    curious |= !strcmp(n, "curious");
    last = n;
  }
  CHECK(changes > 60);
  CHECK(resting > 20 * 60 * 50 / 2);
  CHECK(happy && curious);
}

TEST("behaviour: eyes roll downhill, small tilts are ignored") {
  Personality p = personalities::sunny();
  p.gazeReach = 0;
  Rig r(p);
  r.b.setTilt(0.05f, 0);
  r.run(1000);
  CHECK_NEAR(r.eyes.gazeX(Eye::Left), 0, 0.01);
  r.b.setTilt(0.7f, 0);
  r.run(1000);
  CHECK(r.eyes.gazeX(Eye::Left) > 0.9f);
  r.b.setTilt(-0.7f, 0);
  r.run(1000);
  CHECK(r.eyes.gazeX(Eye::Left) < -0.9f);
}

TEST("behaviour: show() overrides everything until released") {
  Rig r;
  Expression mine = kHappy;
  mine.name = "mine";
  r.b.show(mine, r.now, 0);
  CHECK(!r.b.handle(Event::Shake, r.now));
  r.run(5000);
  CHECK_STR(r.eyes.expression().name, "mine");
  r.b.release(r.now);
  CHECK(r.b.mood() == Mood::Idle);
}

TEST("behaviour: a personality can ignore an event") {
  Personality p = personalities::sunny();
  p.react(Event::Tap) = Reaction();
  Rig r(p);
  CHECK(!r.b.handle(Event::Tap, r.now));
  CHECK(r.b.mood() == Mood::Idle);
}

TEST("behaviour: personalities differ and are self-consistent") {
  for (int i = 0; i < personalities::kCount; ++i) {
    const Personality p = personalities::byIndex(i);
    for (int e = 0; e < kEventCount; ++e) CHECK(p.on[e].first != nullptr && p.on[e].firstMs > 0);
    Personality q = p;
    q.sanitize();
    CHECK(q.sleepAfterMs == p.sleepAfterMs && q.drowsyAfterMs == p.drowsyAfterMs);
    for (int j = 0; j < i; ++j) CHECK(strcmp(p.name, personalities::byIndex(j).name) != 0);
  }
  Rig sunny(personalities::sunny()), grumpy(personalities::grumpy());
  sunny.b.handle(Event::Tap, sunny.now);
  grumpy.b.handle(Event::Tap, grumpy.now);
  CHECK(strcmp(sunny.eyes.expression().name, grumpy.eyes.expression().name) != 0);
}

TEST("behaviour: broken personality settings are repaired") {
  Personality p;
  p.resting = nullptr;
  p.sleepAfterMs = 0;
  p.drowsyAfterMs = 5000;
  p.gazeMinMs = 9000;
  p.gazeMaxMs = 1;
  Rig r(p);
  CHECK(r.b.personality().resting == &kNeutral);
  CHECK(r.b.personality().sleepAfterMs > r.b.personality().drowsyAfterMs);
  r.run(20000);
  CHECK(r.b.mood() == Mood::Asleep);
}

TEST("power: modes follow mood and time asleep") {
  PowerPolicy p;
  CHECK(p.decide(Mood::Idle, 0) == PowerMode::Active);
  CHECK(p.decide(Mood::Reacting, 0) == PowerMode::Active);
  CHECK(p.decide(Mood::Drowsy, 0) == PowerMode::Dimmed);
  CHECK(p.decide(Mood::Asleep, 1000) == PowerMode::Dimmed);
  CHECK(p.decide(Mood::Asleep, 25000) == PowerMode::LightSleep);
  CHECK(p.decide(Mood::Asleep, 600000) == PowerMode::DeepSleep);
  CHECK(p.lightSleepBudget(100000) == 500000);
  CHECK(p.lightSleepBudget(599999) >= 100 && p.lightSleepBudget(700000) >= 100);  // never too short to sleep
}

TEST("power: nothing that is not permitted is ever chosen") {
  const PowerPolicy p;
  const uint32_t ages[] = {0, 24999, 25000, 599999, 600000, 4000000000u};
  for (int bits = 0; bits < 8; ++bits) {
    const SleepPermit ok{bool(bits & 1), bool(bits & 2), bool(bits & 4)};
    for (uint32_t age : ages) {
      const PowerMode m = p.decide(Mood::Asleep, age, ok);
      CHECK(m != PowerMode::ScreenOff || ok.screenOff);
      CHECK(m != PowerMode::LightSleep || ok.lightSleep);
      CHECK(m != PowerMode::DeepSleep || (ok.deepSleep && age >= 600000));
    }
  }
  CHECK(p.decide(Mood::Asleep, 600000, SleepPermit::none()) == PowerMode::Dimmed);
  CHECK(p.lightSleepBudget(1000, false) == 0);
}

TEST("power: sleep modes can be disabled") {
  PowerConfig c;
  c.allowDeepSleep = false;
  CHECK(PowerPolicy(c).decide(Mood::Asleep, 9999999) == PowerMode::LightSleep);
  CHECK(PowerPolicy(c).lightSleepBudget(9999999) == 0);
  c.allowLightSleep = false;
  CHECK(PowerPolicy(c).decide(Mood::Asleep, 9999999) == PowerMode::ScreenOff);
  c.enabled = false;
  CHECK(PowerPolicy(c).decide(Mood::Asleep, 9999999) == PowerMode::Active);
}

TEST("power: config is clamped") {
  PowerConfig c;
  c.activeFps = 0;
  c.dimmedFps = 200;
  c.displayOffAfterMs = 100000;
  c.deepSleepAfterMs = 5;
  PowerPolicy p(c);
  CHECK(p.config().activeFps >= 5 && p.config().dimmedFps <= p.config().activeFps);
  CHECK(p.config().deepSleepAfterMs >= p.config().displayOffAfterMs);
  CHECK(p.framePeriodMs(PowerMode::Active) > 0);
}

// ---------------------------------------------------------------- whole pet, samples in, face out
namespace {
struct PetSink {
  Pet pet{11};
  void onSample(uint32_t now, const Accel& a) {
    pet.onAccel(now, a);
    pet.update(now);
  }
  const char* face() const { return pet.eyes.expression().name; }
};
}  // namespace

TEST("pet: shaking raw samples end in a dizzy face") {
  PetSink s;
  sim::Rig<PetSink> r(s);
  r.still(3000);
  r.shake(800, 1.8f, 5);
  CHECK_STR(s.face(), "dizzy");
}

TEST("pet: picking it up surprises it, tilting moves its eyes") {
  PetSink s;
  sim::Rig<PetSink> r(s);
  r.still(3000);
  r.turnTo({-0.6f, 0.8f, 0}, 500, 0.08f);
  CHECK(s.pet.lastEvent() == Event::PickUp);
  r.hold(5000, 0.1f);
  CHECK(s.pet.eyes.gazeX(Eye::Left) > 0.5f);
}

TEST("pet: upside down is scary, coming back is nice, sideways in between does not matter") {
  PetSink s;
  sim::Rig<PetSink> r(s);
  r.still(3000);
  r.turnTo({0, -1, 0}, 800, 0.05f);
  r.hold(1500, 0.05f);
  CHECK_STR(s.face(), "scared");
  r.hold(5000, 0.05f);
  r.turnTo({1, 0, 0}, 800, 0.05f);
  r.hold(1500, 0.05f);
  r.turnTo({0, 1, 0}, 800, 0.05f);
  r.hold(800, 0.05f);
  CHECK(s.pet.lastEvent() == Event::Righted);
}

TEST("pet: left alone it falls asleep; being held keeps it awake") {
  PetSink a, b;
  sim::Rig<PetSink> ra(a), rb(b);
  ra.still(95000);
  CHECK(a.pet.behavior.mood() == Mood::Asleep);
  rb.still(3000);
  rb.turnTo({0.3f, 0.95f, 0}, 400);
  rb.hold(120000);
  CHECK(b.pet.behavior.mood() != Mood::Asleep);
}

TEST("pet: motion wakes it, and a deep sleep reboot looks the same as a light sleep") {
  PetSink s;
  sim::Rig<PetSink> r(s);
  r.still(95000);
  s.pet.onWake(r.now);
  CHECK(s.pet.behavior.mood() == Mood::Reacting);
  CHECK_STR(s.face(), "surprised");

  Pet fresh(5);
  fresh.onWake(300);
  CHECK(fresh.behavior.mood() == Mood::Reacting);
  CHECK_STR(fresh.eyes.expression().name, "surprised");
}

TEST("pet: same seed and same samples give the same frames") {
  PetSink a, b;
  sim::Rig<PetSink> ra(a), rb(b);
  Canvas ca, cb;
  for (int i = 0; i < 200; ++i) {
    ra.hold(100);
    rb.hold(100);
    a.pet.render(ca);
    b.pet.render(cb);
    if (memcmp(ca.data(), cb.data(), Canvas::kBytes) != 0) {
      CHECK(!"frames differ");
      return;
    }
  }
  CHECK(true);
}

TEST("pet: ten minutes of random abuse never breaks it") {
  PetSink s;
  sim::Rig<PetSink> r(s);
  Rng rng(99);
  Canvas c;
  for (int i = 0; i < 600; ++i) {
    switch (rng.range(uint32_t(0), uint32_t(5))) {
      case 0: r.shake(1000, rng.range(0.0f, 8.0f), rng.range(1.0f, 12.0f)); break;
      case 1: r.still(1000); break;
      case 2: r.hold(1000, rng.range(0.0f, 1.0f)); break;
      case 3: r.turnTo({rng.range(-1.0f, 1.0f), rng.range(-1.0f, 1.0f), rng.range(-1.0f, 1.0f)}, 1000); break;
      case 4:
        s.pet.onTap(r.now);
        r.still(1000);
        break;
      default:
        r.sample({0, 0, 0});
        r.sample({16, -16, 16});
        break;
    }
    s.pet.render(c);
    CHECK(c.litPixels() > 0 && c.litPixels() < 6000);
  }
}

TEST("behaviour: regular attention keeps it awake indefinitely") {
  Rig r;
  for (int i = 0; i < 20; ++i) {
    r.run(30000);
    r.b.handle(Event::Tap, r.now);
    CHECK(r.b.mood() == Mood::Reacting);
  }
}
