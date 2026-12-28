// Writes raw frames from the real engine, for documentation images.
//   render_frames still <expression>       one settled frame
//   render_frames demo                     a scripted scene at 25 fps
// Each frame is 1024 bytes in page order on stdout. SPDX-License-Identifier: MIT
#include <stdio.h>
#include <string.h>

#include "../tests/motion_sim.h"
using namespace nudgling;

static void emit(const Canvas& c) { fwrite(c.data(), 1, Canvas::kBytes, stdout); }

struct Recorder {
  Pet pet{4};
  uint32_t nextFrame = 0;
  bool on = false;
  void onSample(uint32_t now, const Accel& a) {
    pet.onAccel(now, a);
    pet.update(now);
    if (on && int32_t(now - nextFrame) >= 0) {
      nextFrame = now + 40;
      Canvas c;
      pet.render(c);
      emit(c);
    }
  }
};

int main(int argc, char** argv) {
  if (argc == 3 && !strcmp(argv[1], "still")) {
    const Expression* x = expressions::find(argv[2]);
    if (!x) return 1;
    EyeAnimator e;
    e.setAutoBlink(false);
    e.setExpression(*x, 1);
    for (uint32_t t = 0; t < 1400; t += 10) e.update(t);
    Canvas c;
    e.draw(c);
    emit(c);
    return 0;
  }
  if (argc == 2 && !strcmp(argv[1], "demo")) {
    Recorder rec;
    sim::Rig<Recorder> r(rec);
    r.still(2500);
    rec.on = true;
    r.still(1200);
    rec.pet.onTap(r.now);
    r.still(2400);
    r.turnTo({-0.6f, 0.8f, 0}, 600, 0.08f);
    r.hold(900, 0.1f);
    r.turnTo({0.6f, 0.8f, 0}, 700, 0.08f);
    r.hold(900, 0.1f);
    r.turnTo({0, 1, 0}, 500, 0.08f);
    r.shake(900, 1.8f, 5);
    r.still(3600);
    rec.pet.behavior.sleep(r.now);
    r.still(3000);
    return 0;
  }
  fprintf(stderr, "usage: render_frames still <expression> | demo\n");
  return 2;
}
