#pragma once
#include "Arduino.h"
class Preferences {
 public:
  bool begin(const char*, bool = false) { return true; }
  void end() {}
  uint32_t getUInt(const char* k, uint32_t d = 0) {
    auto i = fake::board.flash.find(k);
    return i == fake::board.flash.end() ? d : i->second;
  }
  size_t putUInt(const char* k, uint32_t v) {
    fake::board.flash[k] = v;
    return 4;
  }
};
