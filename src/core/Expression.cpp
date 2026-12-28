// SPDX-License-Identifier: MIT
#include "Expression.h"

#include <string.h>

namespace nudgling {
namespace expressions {

namespace {
// Field order: width, height, radius, outward, down,
//              topInner, topOuter, bottomInner, bottomOuter, topArc, bottomArc
constexpr EyeShape kNeutralEye{1.00f, 1.00f, 1.0f, 0, 0, 0, 0, 0, 0, 0, 0};
constexpr EyeShape kHappyEye{1.08f, 0.90f, 1.0f, 0, -1, 0, 0, 0.16f, 0.16f, 0, 0.42f};
constexpr EyeShape kSadEye{0.95f, 0.90f, 1.0f, 0, 4, 0.06f, 0.46f, 0, 0, 0, 0};
constexpr EyeShape kAngryEye{1.02f, 0.86f, 0.7f, -2, 1, 0.52f, 0.08f, 0, 0, 0, 0};
constexpr EyeShape kSleepyEye{1.06f, 0.92f, 1.0f, 0, 4, 0.56f, 0.62f, 0, 0, 0, 0};
constexpr EyeShape kSurprisedEye{0.94f, 1.28f, 1.7f, 2, -1, 0, 0, 0, 0, 0, 0};
constexpr EyeShape kDizzyEye{1.10f, 1.10f, 2.2f, 1, 0, 0, 0, 0, 0, 0, 0};
constexpr EyeShape kExcitedEye{1.16f, 1.12f, 1.5f, 1, -1, 0, 0, 0.05f, 0.05f, 0, 0.24f};
constexpr EyeShape kAnnoyedEye{1.05f, 0.80f, 0.7f, 0, 2, 0.52f, 0.44f, 0.10f, 0.10f, 0, 0};
constexpr EyeShape kScaredEye{0.70f, 0.92f, 1.4f, -4, 1, 0, 0.16f, 0, 0, 0, 0};
constexpr EyeShape kSleepingEye{1.10f, 0.12f, 1.0f, 0, 10, 0, 0, 0, 0, 0, 0};
}  // namespace

const Expression kNeutral{"neutral", kNeutralEye, kNeutralEye};
const Expression kHappy{"happy", kHappyEye, kHappyEye};
const Expression kSad{"sad", kSadEye, kSadEye, EyeStyle::Solid, 0, 0, 400, 0.7f};
const Expression kAngry{"angry", kAngryEye, kAngryEye, EyeStyle::Solid, 0.5f, 0, 400, 0.5f};
const Expression kCurious{
    "curious", {0.92f, 0.82f, 1.0f, 0, 2, 0.08f, 0.08f, 0, 0, 0, 0}, {1.06f, 1.20f, 1.2f, 0, -2, 0, 0, 0, 0, 0, 0}};
const Expression kSleepy{"sleepy", kSleepyEye, kSleepyEye, EyeStyle::Solid, 0, 1.2f, 3200, 1.6f};
const Expression kSurprised{"surprised", kSurprisedEye, kSurprisedEye, EyeStyle::Solid, 0, 0, 400, 0.0f};
const Expression kDizzy{"dizzy", kDizzyEye, kDizzyEye, EyeStyle::Spiral, 0, 2.0f, 900, 0.0f};
const Expression kExcited{"excited", kExcitedEye, kExcitedEye, EyeStyle::Solid, 0, 3.0f, 320, 1.2f};
const Expression kConfused{"confused",
                           {1.00f, 0.72f, 0.8f, 0, -5, 0.10f, 0.34f, 0, 0, 0, 0},
                           {1.00f, 1.05f, 1.2f, 0, 3, 0, 0, 0.12f, 0, 0, 0}};
const Expression kAnnoyed{"annoyed", kAnnoyedEye, kAnnoyedEye, EyeStyle::Solid, 0, 0, 400, 0.6f};
const Expression kScared{"scared", kScaredEye, kScaredEye, EyeStyle::Solid, 1.6f, 0, 400, 2.0f};
const Expression kSleeping{"sleeping", kSleepingEye, kSleepingEye, EyeStyle::Solid, 0, 1.5f, 3600, 0.0f, true};

const Expression* const kAll[] = {&kNeutral, &kHappy,   &kSad,      &kAngry,   &kCurious, &kSleepy,  &kSurprised,
                                  &kDizzy,   &kExcited, &kConfused, &kAnnoyed, &kScared,  &kSleeping};
const int kCount = int(sizeof(kAll) / sizeof(kAll[0]));

const Expression* find(const char* name) {
  if (!name) return nullptr;
  for (const Expression* e : kAll)
    if (strcmp(e->name, name) == 0) return e;
  return nullptr;
}

}  // namespace expressions
}  // namespace nudgling
