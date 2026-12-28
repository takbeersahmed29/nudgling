// SPDX-License-Identifier: MIT
#include "Personality.h"

#include "Util.h"

namespace nudgling {

using namespace expressions;

const char* toString(Event e) {
  switch (e) {
    case Event::Tap: return "tap";
    case Event::DoubleTap: return "double tap";
    case Event::Shake: return "shake";
    case Event::PickUp: return "pick up";
    case Event::PutDown: return "put down";
    case Event::UpsideDown: return "upside down";
    case Event::Righted: return "righted";
    case Event::Wake: return "wake";
    case Event::Count: break;
  }
  return "?";
}

void Personality::sanitize() {
  if (!resting) resting = &kNeutral;
  if (idleMinMs < 500) idleMinMs = 500;
  if (idleMaxMs < idleMinMs) idleMaxMs = idleMinMs;
  if (gazeMinMs < 100) gazeMinMs = 100;
  if (gazeMaxMs < gazeMinMs) gazeMaxMs = gazeMinMs;
  gazeReach = clampT(gazeReach, 0.0f, 1.0f);
  tiltFollow = clampT(tiltFollow, 0.0f, 1.0f);
  blinkIntervalScale = clampT(blinkIntervalScale, 0.1f, 10.0f);
  if (shakesToAnnoy < 1) shakesToAnnoy = 1;
  if (shakesToAnger <= shakesToAnnoy) shakesToAnger = uint8_t(shakesToAnnoy + 1);
  if (drowsyAfterMs < 1000) drowsyAfterMs = 1000;
  if (sleepAfterMs <= drowsyAfterMs) sleepAfterMs = drowsyAfterMs + 1000;
}

namespace personalities {

Personality sunny() {
  Personality p;
  p.name = "sunny";
  p.react(Event::Tap) = {&kCurious, 1800, nullptr, 0, 2, 0};
  p.react(Event::DoubleTap) = {&kExcited, 2600, &kHappy, 1500, 3, 0};
  p.react(Event::Shake) = {&kDizzy, 2600, &kConfused, 1400, 4, 0};
  p.react(Event::PickUp) = {&kSurprised, 650, &kHappy, 2600, 3, 3000};
  p.react(Event::PutDown) = {&kHappy, 1200, nullptr, 0, 1, 3000};
  p.react(Event::UpsideDown) = {&kScared, 2500, &kConfused, 2000, 3, 1500};
  p.react(Event::Righted) = {&kHappy, 1500, nullptr, 0, 3, 0};
  p.react(Event::Wake) = {&kSurprised, 700, &kHappy, 1800, 3, 0};
  p.annoyed = {&kAnnoyed, 3200, nullptr, 0, 5, 0};
  p.angry = {&kAngry, 4200, &kAnnoyed, 1500, 6, 0};
  p.idle[0] = {&kHappy, 4, 1500, 3000};
  p.idle[1] = {&kCurious, 4, 1500, 3200};
  p.idle[2] = {&kConfused, 1, 1200, 2000};
  p.idle[3] = {&kExcited, 1, 900, 1600};
  return p;
}

Personality grumpy() {
  Personality p = sunny();
  p.name = "grumpy";
  p.resting = &kAnnoyed;
  p.react(Event::Tap) = {&kAngry, 1200, nullptr, 0, 2, 0};
  p.react(Event::DoubleTap) = {&kAngry, 1000, &kCurious, 1500, 3, 0};
  p.react(Event::PickUp) = {&kSurprised, 500, &kAnnoyed, 2500, 3, 3000};
  p.react(Event::PutDown) = {&kNeutral, 1500, nullptr, 0, 1, 3000};
  p.react(Event::Righted) = {&kNeutral, 1500, nullptr, 0, 3, 0};
  p.react(Event::Wake) = {&kSleepy, 1500, &kAngry, 1800, 3, 0};
  p.idle[0] = {&kNeutral, 5, 2000, 5000};
  p.idle[1] = {&kSleepy, 3, 2000, 4000};
  p.idle[2] = {&kHappy, 1, 500, 900};  // caught smiling
  p.idle[3] = {};
  p.shakesToAnnoy = 1;
  p.shakesToAnger = 2;
  p.gazeMinMs = 2500;
  p.gazeMaxMs = 7000;
  p.gazeReach = 0.5f;
  p.blinkIntervalScale = 1.5f;
  return p;
}

Personality shy() {
  Personality p = sunny();
  p.name = "shy";
  p.react(Event::Tap) = {&kScared, 900, &kCurious, 1800, 2, 0};
  p.react(Event::DoubleTap) = {&kSurprised, 900, &kHappy, 1800, 3, 0};
  p.react(Event::PickUp) = {&kScared, 1500, &kCurious, 2200, 3, 3000};
  p.react(Event::Wake) = {&kSleepy, 900, &kCurious, 1800, 3, 0};
  p.annoyed = {&kSad, 3500, nullptr, 0, 5, 0};
  p.angry = {&kScared, 3000, &kSad, 3000, 6, 0};
  p.idle[0] = {&kCurious, 5, 1200, 2600};
  p.idle[1] = {&kScared, 1, 500, 900};
  p.idle[2] = {&kHappy, 2, 1000, 2000};
  p.idle[3] = {&kSad, 1, 1200, 2200};
  p.gazeMinMs = 500;
  p.gazeMaxMs = 2400;
  p.gazeReach = 1.0f;
  p.blinkIntervalScale = 0.7f;
  return p;
}

Personality zoomy() {
  Personality p = sunny();
  p.name = "zoomy";
  p.react(Event::Tap) = {&kExcited, 1500, nullptr, 0, 2, 0};
  p.react(Event::PickUp) = {&kExcited, 3200, nullptr, 0, 3, 3000};
  p.react(Event::Shake) = {&kDizzy, 1500, &kExcited, 1800, 4, 0};
  p.react(Event::Wake) = {&kExcited, 2500, nullptr, 0, 3, 0};
  p.idle[0] = {&kExcited, 5, 800, 2000};
  p.idle[1] = {&kHappy, 3, 1000, 2000};
  p.idle[2] = {&kSurprised, 1, 400, 800};
  p.idle[3] = {&kCurious, 2, 700, 1500};
  p.shakesToAnnoy = 6;
  p.shakesToAnger = 9;
  p.idleMinMs = 3000;
  p.idleMaxMs = 8000;
  p.gazeMinMs = 300;
  p.gazeMaxMs = 1400;
  p.gazeReach = 1.0f;
  p.drowsyAfterMs = 120000;
  p.sleepAfterMs = 160000;
  return p;
}

Personality byIndex(int i) {
  switch (i) {
    case 1: return grumpy();
    case 2: return shy();
    case 3: return zoomy();
    default: return sunny();
  }
}

}  // namespace personalities
}  // namespace nudgling
