// Nudgling - 1-bit framebuffer. SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <string.h>

namespace nudgling {

/// 128x64 monochrome framebuffer in SSD1306/SH1106 page order: byte = x + (y / 8) * 128,
/// bit 0 at the top of the page. The layout matches Adafruit_SSD1306::getBuffer(), so the
/// eye engine can also draw into other display libraries (see examples/AdafruitGfxEyes).
class Canvas {
 public:
  static constexpr int kWidth = 128;
  static constexpr int kHeight = 64;
  static constexpr int kBytes = kWidth * kHeight / 8;

  void clear() { memset(buf_, 0, sizeof(buf_)); }

  void set(int x, int y, bool on = true) {
    if (x < 0 || y < 0 || x >= kWidth || y >= kHeight) return;
    uint8_t& b = buf_[x + (y >> 3) * kWidth];
    const uint8_t m = uint8_t(1u << (y & 7));
    b = on ? uint8_t(b | m) : uint8_t(b & ~m);
  }

  bool get(int x, int y) const {
    if (x < 0 || y < 0 || x >= kWidth || y >= kHeight) return false;
    return (buf_[x + (y >> 3) * kWidth] >> (y & 7)) & 1;
  }

  /// Vertical run of lit pixels, y0..y1 inclusive. Clipped to the screen.
  void column(int x, int y0, int y1);
  /// Filled square "pen" of the given size with its top-left corner at (x, y).
  void dot(int x, int y, int size, bool on = true);
  /// Outline letter Z, used by the sleeping expression.
  void letterZ(int x, int y, int size);

  int litPixels() const;

  uint8_t* data() { return buf_; }
  const uint8_t* data() const { return buf_; }

 private:
  uint8_t buf_[kBytes] = {};
};

}  // namespace nudgling
