// SPDX-License-Identifier: MIT
#ifdef ARDUINO
#include "OledDisplay.h"

namespace nudgling {

namespace {
constexpr uint8_t kCommands = 0x00, kData = 0x40;
// The ESP32 Wire buffer holds 128 bytes, including the control byte.
constexpr int kChunk = 120;
}  // namespace

bool OledDisplay::commands(const uint8_t* c, size_t n) {
  wire_.beginTransmission(cfg_.address);
  wire_.write(kCommands);
  wire_.write(c, n);
  return wire_.endTransmission() == 0;
}

OledController OledDisplay::detect() {
  // The low bits of the status register differ between controllers. This trick is known from
  // Larry Bank's ss_oled library. It is not in the datasheets, so it stays a best guess.
  wire_.beginTransmission(cfg_.address);
  wire_.write(uint8_t(0x00));
  if (wire_.endTransmission(false) != 0) return OledController::SSD1306;
  if (wire_.requestFrom(int(cfg_.address), 1) != 1) return OledController::SSD1306;
  return (wire_.read() & 0x0F) == 0x08 ? OledController::SH1106 : OledController::SSD1306;
}

bool OledDisplay::begin(const Config& cfg) {
  cfg_ = cfg;
  wire_.beginTransmission(cfg_.address);
  if (wire_.endTransmission() != 0) return false;
  controller_ = cfg_.controller == OledController::Auto ? detect() : cfg_.controller;

  const uint8_t seg = cfg_.rotate180 ? 0xA0 : 0xA1;
  const uint8_t com = cfg_.rotate180 ? 0xC0 : 0xC8;
  const uint8_t common[] = {
      0xAE,        // display off
      0xD5, 0x80,  // clock
      0xA8, 0x3F,  // 64 rows
      0xD3, 0x00,  // no vertical offset
      0x40,        // start line 0
      seg,  com,   // orientation
      0xDA, 0x12,  // row pin layout
      0x81, 0xCF,  // contrast
      0xD9, 0xF1,  // pre-charge
      0xDB, 0x40,  // VCOMH
      0xA4,        // show memory contents
      0xA6,        // not inverted
  };
  bool ok = commands(common, sizeof(common));
  if (controller_ == OledController::SSD1306) {
    const uint8_t pageMode[] = {0x20, 0x02};  // the addressing mode that SH1106 also uses
    ok = commands(pageMode, sizeof(pageMode)) && ok;
  }
  fresh_ = false;
  ok = show(Canvas()) && ok;  // clear memory before switching on, so no noise flashes up
  setPower(true);
  return ok;
}

void OledDisplay::setContrast(uint8_t value) {
  const uint8_t c[] = {0x81, value};
  commands(c, sizeof(c));
}

void OledDisplay::setPower(bool on) {
  if (controller_ == OledController::SH1106) {
    const uint8_t c[] = {0xAD, uint8_t(on ? 0x8B : 0x8A), uint8_t(on ? 0xAF : 0xAE)};
    commands(c, sizeof(c));
  } else if (on) {
    const uint8_t c[] = {0x8D, 0x14, 0xAF};
    commands(c, sizeof(c));
  } else {
    const uint8_t c[] = {0xAE, 0x8D, 0x10};
    commands(c, sizeof(c));
  }
}

bool OledDisplay::sendRun(int page, int x0, int x1, const uint8_t* row) {
  // SH1106 memory is 132 columns wide with the visible 128 in the middle.
  const int col = x0 + (controller_ == OledController::SH1106 ? 2 : 0);
  const uint8_t at[] = {uint8_t(0xB0 | page), uint8_t(col & 0x0F), uint8_t(0x10 | (col >> 4))};
  if (!commands(at, sizeof(at))) return false;
  for (int x = x0; x <= x1; x += kChunk) {
    const int n = x1 - x + 1 < kChunk ? x1 - x + 1 : kChunk;
    wire_.beginTransmission(cfg_.address);
    wire_.write(kData);
    wire_.write(row + x, size_t(n));
    if (wire_.endTransmission() != 0) return false;
    bytes_ += uint32_t(n);
  }
  return true;
}

bool OledDisplay::show(const Canvas& c) {
  for (int page = 0; page < Canvas::kHeight / 8; ++page) {
    const uint8_t* now = c.data() + page * Canvas::kWidth;
    uint8_t* old = last_.data() + page * Canvas::kWidth;
    int x0 = 0, x1 = Canvas::kWidth - 1;
    if (fresh_) {
      while (x0 <= x1 && now[x0] == old[x0]) ++x0;
      while (x1 > x0 && now[x1] == old[x1]) --x1;
      if (x0 > x1) continue;
    }
    if (!sendRun(page, x0, x1, now)) {
      fresh_ = false;
      return false;
    }
    memcpy(old + x0, now + x0, size_t(x1 - x0 + 1));
  }
  fresh_ = true;
  return true;
}

}  // namespace nudgling
#endif
