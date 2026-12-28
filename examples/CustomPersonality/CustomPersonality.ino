// Gives the pet a personality of its own. A personality is a table: event -> reaction.
// SPDX-License-Identifier: MIT
#include <Nudgling.h>
using namespace nudgling;
using namespace nudgling::expressions;

Personality nightOwl() {
  Personality p = personalities::sunny();  // start from an existing one, change what you like
  p.name = "night owl";
  p.resting = &kSleepy;

  // {first face, ms, second face, ms, priority, cooldown ms}
  p.react(Event::Tap) = {&kAnnoyed, 1200, &kSleepy, 1000, 2, 0};
  p.react(Event::DoubleTap) = {&kSurprised, 600, &kExcited, 3000, 3, 0};  // fine, I am up
  p.react(Event::PutDown) = Reaction();                                   // does not care

  // {face, weight, shortest ms, longest ms}
  p.idle[0] = {&kNeutral, 3, 1000, 2500};
  p.idle[1] = {&kCurious, 1, 1000, 2000};
  p.idle[2] = p.idle[3] = IdleMood();

  p.gazeMinMs = 3000;
  p.gazeMaxMs = 9000;
  p.drowsyAfterMs = 5UL * 60 * 1000;  // but it never quite falls asleep
  p.sleepAfterMs = 20UL * 60 * 1000;
  return p;
}

NudglingApp app;

void setup() {
  Serial.begin(115200);
  AppConfig cfg;  // default wiring
  cfg.personality = nightOwl();
  app.begin(cfg);
}

void loop() { app.loop(); }
