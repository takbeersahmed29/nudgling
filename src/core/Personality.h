// Personalities: tables that say how the pet feels about things. SPDX-License-Identifier: MIT
#pragma once
#include "Expression.h"
#include "Motion.h"

namespace nudgling {

/// Everything the pet can react to.
enum class Event : uint8_t { Tap, DoubleTap, Shake, PickUp, PutDown, UpsideDown, Righted, Wake, Count };
constexpr int kEventCount = int(Event::Count);
const char* toString(Event e);

/// What to do about an event: show one expression, then optionally a second one.
struct Reaction {
  const Expression* first = nullptr;  ///< nullptr = ignore the event
  uint16_t firstMs = 0;
  const Expression* then = nullptr;  ///< nullptr = go straight back to resting
  uint16_t thenMs = 0;
  uint8_t priority = 1;     ///< interrupts a running reaction of equal or lower priority
  uint16_t cooldownMs = 0;  ///< ignore repeats of this event for this long
};

/// Something to do when nothing is happening.
struct IdleMood {
  const Expression* expression = nullptr;
  uint8_t weight = 0;  ///< relative chance of being picked
  uint16_t minMs = 0, maxMs = 0;
};

struct Personality {
  static constexpr int kIdleMoods = 5;

  const char* name = "custom";
  const Expression* resting = &expressions::kNeutral;
  Reaction on[kEventCount];
  IdleMood idle[kIdleMoods];
  uint32_t idleMinMs = 7000, idleMaxMs = 18000;  ///< time between idle moods
  uint32_t gazeMinMs = 900, gazeMaxMs = 3800;    ///< time between glances
  float gazeReach = 0.8f;                        ///< how far it glances, 0..1
  float blinkIntervalScale = 1.0f;
  float tiltFollow = 1.0f;  ///< how strongly the eyes roll downhill, 0..1

  // Patience: shakes inside annoyWindowMs that turn `shake` into `annoyed`, then `angry`.
  uint8_t shakesToAnnoy = 3;
  uint8_t shakesToAnger = 5;
  uint32_t annoyWindowMs = 12000;
  Reaction annoyed;
  Reaction angry;

  uint32_t drowsyAfterMs = 60000;  ///< quiet time before getting sleepy
  uint32_t sleepAfterMs = 90000;   ///< quiet time before falling asleep

  Reaction& react(Event e) { return on[int(e)]; }
  const Reaction& react(Event e) const { return on[int(e)]; }

  void sanitize();
};

namespace personalities {
Personality sunny();   ///< friendly and curious. The default.
Personality grumpy();  ///< tolerates you
Personality shy();     ///< easily startled, warms up slowly
Personality zoomy();   ///< too much coffee

constexpr int kCount = 4;
Personality byIndex(int i);
}  // namespace personalities

}  // namespace nudgling
