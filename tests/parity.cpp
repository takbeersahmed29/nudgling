// Prints a digest of frames from a fixed input. tests/simulator/engine.test.mjs runs the same
// input through the WebAssembly build and compares pixels. SPDX-License-Identifier: MIT
#include <stdio.h>

#include "NudglingCore.h"
using namespace nudgling;

int main() {
  Pet pet(1234);
  Canvas c;
  for (uint32_t i = 1; i <= 6000; ++i) {
    const uint32_t now = 1000 + i * 10;
    const float wobble = float(int((i * 37) % 201) - 100) / 100.0f;
    const float amp = (i / 500) % 3 == 1 ? 2.0f : (i / 500) % 3 == 2 ? 0.2f : 0.01f;
    if (i % 1700 == 0) pet.onTap(now);
    pet.onAccel(now, {wobble * amp, 1.0f, 0.0f});
    pet.update(now);
    if (i % 100 == 0) {
      pet.render(c);
      for (int k = 0; k < Canvas::kBytes; ++k) printf("%02x", c.data()[k]);
      printf("\n");
    }
  }
}
