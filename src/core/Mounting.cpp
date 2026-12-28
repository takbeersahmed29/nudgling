// SPDX-License-Identifier: MIT
#include "Mounting.h"

namespace nudgling {

int batteryPercent(int mv) {
  // Typical 4.2 V LiPo open-circuit curve. Cells differ, so treat the result as a guide.
  static const int16_t t[][2] = {{3300, 0},  {3600, 8},  {3700, 18}, {3750, 30}, {3800, 45},
                                 {3850, 55}, {3920, 68}, {4000, 80}, {4100, 92}, {4180, 100}};
  constexpr int n = int(sizeof(t) / sizeof(t[0]));
  if (mv <= t[0][0]) return 0;
  for (int i = 1; i < n; ++i)
    if (mv <= t[i][0]) return t[i - 1][1] + (mv - t[i - 1][0]) * (t[i][1] - t[i - 1][1]) / (t[i][0] - t[i - 1][0]);
  return 100;
}

}  // namespace nudgling
