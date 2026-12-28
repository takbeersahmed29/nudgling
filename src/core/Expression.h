// Expression definitions: plain data, no code. SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

namespace nudgling {

/// Shape of one eye, relative to EyeConfig, so expressions keep working at any eye size.
/// "Inner" is the side next to the nose, "outer" the side next to the ear. Both eyes can
/// therefore share one shape and still come out mirrored.
///
/// Lid values are fractions of the eye height that the lid covers:
///   0 = lid out of the way, 0.5 = covers half the eye, 1 = fully closed.
struct EyeShape {
  float width = 1.0f;        ///< multiplies EyeConfig::width
  float height = 1.0f;       ///< multiplies EyeConfig::height
  float radius = 1.0f;       ///< multiplies EyeConfig::radius
  float outward = 0.0f;      ///< pixels away from the nose
  float down = 0.0f;         ///< pixels towards the bottom of the screen
  float topInner = 0.0f;     ///< upper lid, nose side   (high = angry)
  float topOuter = 0.0f;     ///< upper lid, ear side    (high = sad)
  float bottomInner = 0.0f;  ///< lower lid, nose side
  float bottomOuter = 0.0f;  ///< lower lid, ear side
  float topArc = 0.0f;       ///< extra cover from the upper lid at the eye centre
  float bottomArc = 0.0f;    ///< extra cover from the lower lid at the eye centre (high = smile)

  static constexpr int kFields = 11;
};
static_assert(sizeof(EyeShape) == EyeShape::kFields * sizeof(float), "EyeShape must stay all floats");

enum class EyeStyle : uint8_t {
  Solid,   ///< filled rounded shape
  Spiral,  ///< rotating spiral
};

struct Expression {
  const char* name;
  EyeShape left;
  EyeShape right;
  EyeStyle style = EyeStyle::Solid;
  float tremble = 0.0f;           ///< random jitter, pixels
  float bounce = 0.0f;            ///< vertical bounce, pixels
  uint16_t bouncePeriodMs = 400;  ///< time for one bounce
  float blinkRate = 1.0f;         ///< 1 = normal, 2 = twice as often, 0 = never
  bool snore = false;             ///< draw floating Zs
};

/// Built-in expressions. They are ordinary objects: copy one and edit it to make your own.
namespace expressions {
extern const Expression kNeutral;
extern const Expression kHappy;
extern const Expression kSad;
extern const Expression kAngry;
extern const Expression kCurious;
extern const Expression kSleepy;
extern const Expression kSurprised;
extern const Expression kDizzy;
extern const Expression kExcited;
extern const Expression kConfused;
extern const Expression kAnnoyed;
extern const Expression kScared;
extern const Expression kSleeping;

extern const Expression* const kAll[];
extern const int kCount;

/// Case-sensitive lookup by name. Returns nullptr when there is no such expression.
const Expression* find(const char* name);
}  // namespace expressions

}  // namespace nudgling
