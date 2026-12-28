// SSD1306 / SH1106 128x64 I2C display. SPDX-License-Identifier: MIT
#pragma once
#ifdef ARDUINO
#include <Arduino.h>
#include <Wire.h>

#include "../core/Canvas.h"

namespace nudgling {

enum class OledController : uint8_t {
  Auto,     ///< ask the display. Works on most modules; set it by hand if the picture is wrong.
  SSD1306,  ///< most 0.96" modules (SSD1315 modules use this too)
  SH1106,   ///< most 1.3" modules
};

class OledDisplay {
 public:
  struct Config {
    uint8_t address = 0x3C;  ///< 0x3D on some modules. Boards may print it as 0x78 / 0x7A.
    OledController controller = OledController::Auto;
    bool rotate180 = false;
  };

  explicit OledDisplay(TwoWire& wire = Wire) : wire_(wire) {}

  /// Wire must already be running. Returns false if nothing answers at the address.
  bool begin(const Config& cfg);
  bool begin() { return begin(Config()); }

  /// Sends the pixels that changed since the last call. A full frame takes about 26 ms at
  /// 400 kHz; a typical eye frame changes far less.
  bool show(const Canvas& c);
  /// Forces the next show() to send everything.
  void invalidate() { fresh_ = false; }

  void setContrast(uint8_t value);
  /// Off also stops the display's charge pump. The picture is kept in display memory.
  void setPower(bool on);

  OledController controller() const { return controller_; }
  uint32_t bytesSent() const { return bytes_; }

 private:
  bool commands(const uint8_t* c, size_t n);
  bool sendRun(int page, int x0, int x1, const uint8_t* row);
  OledController detect();

  TwoWire& wire_;
  Config cfg_;
  OledController controller_ = OledController::SSD1306;
  Canvas last_;
  bool fresh_ = false;
  uint32_t bytes_ = 0;
};

}  // namespace nudgling
#endif
