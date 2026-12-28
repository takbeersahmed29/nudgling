// SPDX-License-Identifier: MIT
#include "Canvas.h"

namespace nudgling {

void Canvas::column(int x, int y0, int y1) {
  if (x < 0 || x >= kWidth || y1 < 0 || y0 >= kHeight || y1 < y0) return;
  if (y0 < 0) y0 = 0;
  if (y1 >= kHeight) y1 = kHeight - 1;
  const int p0 = y0 >> 3, p1 = y1 >> 3;
  const uint8_t first = uint8_t(0xFFu << (y0 & 7));
  const uint8_t last = uint8_t(0xFFu >> (7 - (y1 & 7)));
  uint8_t* b = buf_ + x + p0 * kWidth;
  if (p0 == p1) {
    *b |= uint8_t(first & last);
    return;
  }
  *b |= first;
  for (int p = p0 + 1; p < p1; ++p) *(b += kWidth) = 0xFF;
  *(b + kWidth) |= last;
}

void Canvas::dot(int x, int y, int size, bool on) {
  for (int i = 0; i < size; ++i)
    for (int j = 0; j < size; ++j) set(x + i, y + j, on);
}

void Canvas::letterZ(int x, int y, int size) {
  for (int i = 0; i < size; ++i) {
    set(x + i, y);
    set(x + i, y + size - 1);
    set(x + size - 1 - i, y + i);
  }
}

int Canvas::litPixels() const {
  int n = 0;
  for (uint8_t b : buf_)
    for (; b; b = uint8_t(b & (b - 1))) ++n;
  return n;
}

}  // namespace nudgling
