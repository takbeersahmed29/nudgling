// C interface between the firmware core and the browser. SPDX-License-Identifier: MIT
#include <stddef.h>

#include "NudglingCore.h"
using namespace nudgling;

#define EXPORT(name) extern "C" __attribute__((export_name(#name))) auto name

// The core needs no C++ standard library, so the module is built without one.
inline void* operator new(size_t, void* p) noexcept { return p; }

namespace {
alignas(Pet) unsigned char storage[sizeof(Pet)];
Pet* pet = nullptr;
Canvas canvas;
EyeConfig eyeCfg;
Personality who;
Expression custom = expressions::kNeutral;
}  // namespace

EXPORT(init)(uint32_t seed)->void {
  who = personalities::sunny();
  eyeCfg = EyeConfig();
  pet = new (storage) Pet(seed, eyeCfg, MotionConfig(), who);
}
EXPORT(update)(uint32_t now)->void { pet->update(now); }
EXPORT(accel)(uint32_t now, float x, float y, float z)->void { pet->onAccel(now, {x, y, z}); }
EXPORT(tap)(uint32_t now)->void { pet->onTap(now); }
EXPORT(render)()->const uint8_t* {
  pet->render(canvas);
  return canvas.data();
}

EXPORT(personality)(int i)->void {
  who = personalities::byIndex(i);
  pet->behavior.setPersonality(who);
}
EXPORT(sleepTimes)(uint32_t drowsyMs, uint32_t asleepMs)->void {
  who.drowsyAfterMs = drowsyMs;
  who.sleepAfterMs = asleepMs;
  pet->behavior.setPersonality(who);
}
EXPORT(sleepNow)(uint32_t now)->void { pet->behavior.sleep(now); }
EXPORT(wake)(uint32_t now)->void { pet->onWake(now); }

/// 0 width, 1 height, 2 spacing, 3 radius, 4 speed
EXPORT(eye)(int field, float v)->void {
  float* f[] = {&eyeCfg.width, &eyeCfg.height, &eyeCfg.spacing, &eyeCfg.radius, &eyeCfg.speed};
  if (field < 0 || field > 4) return;
  *f[field] = v;
  pet->eyes.setConfig(eyeCfg);
}
EXPORT(blink)(int eye)->void { pet->eyes.blink(Eye(eye)); }

EXPORT(faceCount)()->int { return expressions::kCount; }
EXPORT(faceName)(int i)->const char* { return expressions::kAll[i]->name; }
EXPORT(show)(int i, uint32_t now, uint32_t ms)->void { pet->behavior.show(*expressions::kAll[i], now, uint16_t(ms)); }
EXPORT(release)(uint32_t now)->void { pet->behavior.release(now); }

// Expression editor: JS writes the 22 shape floats (left eye, then right) in place.
EXPORT(customShapes)()->float* { return &custom.left.width; }
EXPORT(customLoad)(int i)->void { custom = *expressions::kAll[i]; }
EXPORT(customExtra)(int field)->float {
  return field == 0   ? custom.tremble
         : field == 1 ? custom.bounce
         : field == 2 ? float(custom.bouncePeriodMs)
                      : custom.blinkRate;
}
EXPORT(customSetExtra)(int field, float v)->void {
  if (field == 0) custom.tremble = v;
  if (field == 1) custom.bounce = v;
  if (field == 2) custom.bouncePeriodMs = uint16_t(v);
  if (field == 3) custom.blinkRate = v;
}
/// 0 = solid, 1 = spiral, plus 2 if it snores
EXPORT(customStyle)()->int { return int(custom.style) + (custom.snore ? 2 : 0); }
EXPORT(customShow)(uint32_t now)->void {
  custom.name = "custom";
  pet->behavior.show(custom, now, 0);
}

EXPORT(face)()->const char* { return pet->eyes.expression().name; }
EXPORT(mood)()->const char* { return toString(pet->behavior.mood()); }
EXPORT(asleepFor)(uint32_t now)->uint32_t { return pet->behavior.asleepFor(now); }
EXPORT(reactions)()->uint32_t { return pet->reactions(); }
EXPORT(lastEvent)()->const char* { return toString(pet->lastEvent()); }
EXPORT(intensity)()->float { return pet->motion.intensity(); }
EXPORT(held)()->int { return pet->motion.held(); }
EXPORT(orientation)()->const char* { return toString(pet->motion.orientation()); }

static_assert(sizeof(EyeShape) == 11 * sizeof(float), "editor layout");
static_assert(offsetof(Expression, right) - offsetof(Expression, left) == sizeof(EyeShape), "editor layout");
