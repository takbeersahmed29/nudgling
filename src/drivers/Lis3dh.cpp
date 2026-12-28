// Register names and values follow the ST LIS3DH datasheet (DocID17530).
// SPDX-License-Identifier: MIT
#ifdef ARDUINO
#include "Lis3dh.h"

namespace nudgling {

namespace {
enum Reg : uint8_t {
  WHO_AM_I = 0x0F,
  CTRL_REG1 = 0x20,
  CTRL_REG2 = 0x21,
  CTRL_REG3 = 0x22,
  CTRL_REG4 = 0x23,
  CTRL_REG5 = 0x24,
  CTRL_REG6 = 0x25,
  REFERENCE = 0x26,
  OUT_X_L = 0x28,
  INT1_CFG = 0x30,
  INT1_SRC = 0x31,
  INT1_THS = 0x32,
  INT1_DURATION = 0x33,
  CLICK_CFG = 0x38,
  CLICK_SRC = 0x39,
  CLICK_THS = 0x3A,
  TIME_LIMIT = 0x3B,
  TIME_LATENCY = 0x3C,
};
constexpr uint8_t kId = 0x33;
constexpr uint8_t kAutoIncrement = 0x80;

uint8_t steps(float g, float lsb) {
  const int n = int(g / lsb + 0.5f);
  return uint8_t(clampT(n, 1, 127));
}
}  // namespace

bool Lis3dh::write(uint8_t reg, uint8_t value) {
  wire_.beginTransmission(addr_);
  wire_.write(reg);
  wire_.write(value);
  return wire_.endTransmission() == 0;
}

bool Lis3dh::read(uint8_t reg, uint8_t* out, uint8_t n) {
  wire_.beginTransmission(addr_);
  wire_.write(uint8_t(n > 1 ? reg | kAutoIncrement : reg));
  if (wire_.endTransmission(false) != 0) return false;
  if (wire_.requestFrom(int(addr_), int(n)) != n) return false;
  for (uint8_t i = 0; i < n; ++i) out[i] = uint8_t(wire_.read());
  return true;
}

bool Lis3dh::begin(float tapG) {
  tapG_ = tapG;
  for (uint8_t a : {uint8_t(0x18), uint8_t(0x19)}) {
    addr_ = a;
    // Ask whether anyone is there first: reading from an empty address makes the ESP32 core
    // print alarming driver errors.
    wire_.beginTransmission(a);
    if (wire_.endTransmission() != 0) continue;
    uint8_t id = 0;
    if (read(WHO_AM_I, &id, 1) && id == kId) return configure();
  }
  addr_ = 0;
  return false;
}

bool Lis3dh::configure() {
  bool ok = write(CTRL_REG1, 0x77);   // 400 Hz, X Y Z on
  ok = write(CTRL_REG2, 0x04) && ok;  // high-pass filter for the click engine only
  ok = write(CTRL_REG3, 0x00) && ok;  // INT1 unused while awake
  ok = write(CTRL_REG4, 0x98) && ok;  // block update, +/-4 g, 12-bit
  ok = write(CTRL_REG5, 0x00) && ok;
  ok = write(CTRL_REG6, 0x00) && ok;  // interrupts active high
  ok = write(INT1_CFG, 0x00) && ok;
  ok = write(CLICK_CFG, 0x15) && ok;                                      // single click on any axis
  ok = write(CLICK_THS, uint8_t(0x80 | steps(tapG_, 4.0f / 128))) && ok;  // latched until read
  ok = write(TIME_LIMIT, 8) && ok;                                        // over within 20 ms
  ok = write(TIME_LATENCY, 20) && ok;                                     // then ignore 50 ms of ringing
  uint8_t discard;
  return read(CLICK_SRC, &discard, 1) && ok;
}

bool Lis3dh::read(Accel& out) {
  uint8_t b[6];
  if (!addr_ || !read(OUT_X_L, b, 6)) return false;
  auto g = [&](int i) { return float(int16_t(b[i] | (b[i + 1] << 8)) >> 4) * 0.002f; };  // 2 mg per step
  out = {g(0), g(2), g(4)};
  return true;
}

bool Lis3dh::tapped() {
  uint8_t src = 0;
  return addr_ && read(CLICK_SRC, &src, 1) && (src & 0x50) == 0x50;  // IA and SClick
}

bool Lis3dh::armWake(float wakeG) {
  if (!addr_) return false;
  bool ok = write(CLICK_CFG, 0x00);
  ok = write(CTRL_REG6, 0x00) && ok;  // interrupts active high
  ok = write(CTRL_REG1, 0x3F) && ok;  // 25 Hz, low-power mode
  ok = write(CTRL_REG4, 0x80) && ok;  // +/-2 g
  ok = write(CTRL_REG2, 0x01) && ok;  // high-pass filter for interrupt 1: removes gravity
  ok = write(INT1_THS, steps(wakeG, 0.016f)) && ok;
  ok = write(INT1_DURATION, 0x00) && ok;
  ok = write(CTRL_REG5, 0x08) && ok;  // latch INT1 until INT1_SRC is read
  ok = write(CTRL_REG3, 0x40) && ok;  // route interrupt 1 to the INT1 pin
  delay(90);                          // let the new rate settle: two samples at 25 Hz
  uint8_t discard;
  ok = read(REFERENCE, &discard, 1) && ok;  // zero the high-pass filter at the current position
  ok = write(INT1_CFG, 0x2A) && ok;         // any axis above threshold
  ok = read(INT1_SRC, &discard, 1) && ok;
  // Trust, but verify: these two registers decide whether anything can wake the ESP32.
  uint8_t route = 0, config = 0;
  ok = read(CTRL_REG3, &route, 1) && read(INT1_CFG, &config, 1) && ok;
  return ok && route == 0x40 && config == 0x2A;
}

bool Lis3dh::driveInt1(bool high) {
  // With no interrupt pending, INT1 rests at its inactive level, so changing the polarity moves it.
  return addr_ && write(CTRL_REG6, high ? 0x02 : 0x00);
}

}  // namespace nudgling
#endif
