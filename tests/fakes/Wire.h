#pragma once
#include "Arduino.h"
class TwoWire {
 public:
  bool begin(int, int, uint32_t) { return true; }
  void beginTransmission(uint8_t a) {
    addr_ = a;
    out_.clear();
  }
  size_t write(uint8_t b) {
    out_.push_back(b);
    return 1;
  }
  size_t write(const uint8_t* p, size_t n) {
    out_.insert(out_.end(), p, p + n);
    return n;
  }
  uint8_t endTransmission(bool stop = true);
  uint8_t requestFrom(int addr, int n);
  int read();

 private:
  uint8_t addr_ = 0, reg_ = 0;
  bool increment_ = false;
  std::vector<uint8_t> out_, in_;
};
extern TwoWire Wire;
