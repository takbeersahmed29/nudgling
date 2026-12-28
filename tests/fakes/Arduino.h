#pragma once
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fake_board.h"

#define RTC_DATA_ATTR
#define ARDUINO_USB_MODE 1
#define ARDUINO_USB_CDC_ON_BOOT 1
#define CONFIG_IDF_TARGET_ESP32C3 1
enum { INPUT, OUTPUT, INPUT_PULLUP, INPUT_PULLDOWN };
#define HIGH 1
#define LOW 0

uint32_t millis();
void delay(uint32_t ms);
void delayMicroseconds(uint32_t us);
inline void pinMode(uint8_t, uint8_t) {}
int digitalRead(uint8_t pin);
uint32_t analogReadMilliVolts(uint8_t pin);
#ifndef __APPLE__
size_t fake_strlcpy(char* dst, const char* src, size_t n);
#define strlcpy fake_strlcpy
#endif

struct HWCDC {
  void begin(unsigned long) {}
  void setTxTimeoutMs(uint32_t) {}
  void flush() {}
  int available() { return int(fake::board.input.size()); }
  int read();
  void println(const char* s) { fake::board.log += std::string(s) + "\n"; }
  void printf(const char* f, ...) __attribute__((format(printf, 2, 3)));
  static bool isPlugged() { return fake::board.usbHost; }
};
extern HWCDC Serial;
struct EspClass {
  uint32_t getFreeHeap() { return 100000; }
};
extern EspClass ESP;
