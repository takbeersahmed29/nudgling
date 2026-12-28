// SPDX-License-Identifier: MIT
#include "fake_board.h"

#include "Arduino.h"
#include "Wire.h"
#include "esp_sleep.h"

fake::Board fake::board;
HWCDC Serial;
EspClass ESP;
TwoWire Wire;
using fake::board;

namespace {
constexpr int kIntPin = 3;
constexpr uint8_t kSensor = 0x18, kOled = 0x3C;
enum : uint8_t { CTRL3 = 0x22, CTRL6 = 0x25, INT1_CFG = 0x30, INT1_SRC = 0x31, CLICK_SRC = 0x39 };
bool sensorAnswers() { return board.sensorPresent && !(board.dieInWakeMode && board.reg[INT1_CFG]); }
}  // namespace

// ---------------------------------------------------------------- sensor
int fake::Board::intLevel() const {
  if (intStuckHigh) return 1;
  if (!intWireConnected || !sensorPresent) return 0;  // the ESP32's pull-down wins
  const bool asserted = latched && (reg[CTRL3] & 0x40);
  const bool activeLow = reg[CTRL6] & 0x02;
  return asserted != activeLow;
}
void fake::Board::motion() {
  if (reg[INT1_CFG]) latched = true;
}
void fake::Board::reboot(int cause) {
  bootCause = lastCause = cause;
  gpioArmed = gpioSource = false;
  timerUs = deepMask = 0;
  displayOn = false;
}

uint8_t TwoWire::endTransmission(bool) {
  if (addr_ == kOled) {
    if (!board.displayPresent) return 2;
    if (out_.size() > 1 && out_[0] == 0x00)
      for (uint8_t c : out_) {
        if (c == 0xAF) board.displayOn = true;
        if (c == 0xAE) board.displayOn = false;
      }
    return 0;
  }
  if (addr_ != kSensor || !sensorAnswers()) return 2;
  if (out_.empty()) return 0;
  reg_ = out_[0] & 0x7F;
  increment_ = out_[0] & 0x80;
  for (size_t i = 1; i < out_.size(); ++i) {
    if (reg_ == board.failWritesTo) return 3;
    board.reg[reg_] = out_[i];
    if (reg_ == INT1_CFG) board.latched = out_[i] && board.selfTriggers;
  }
  return 0;
}
uint8_t TwoWire::requestFrom(int addr, int n) {
  in_.clear();
  if (addr == kOled) {
    in_.assign(size_t(n), 0);
    return uint8_t(n);
  }
  if (addr != kSensor || !sensorAnswers()) return 0;
  board.reg[0x0F] = 0x33;
  for (int i = 0; i < 3; ++i) {
    board.reg[0x28 + 2 * i] = uint8_t(board.axis[i] & 0xFF);
    board.reg[0x29 + 2 * i] = uint8_t(uint16_t(board.axis[i]) >> 8);
  }
  for (int i = 0; i < n; ++i) {
    const uint8_t r = uint8_t(reg_ + (increment_ ? i : 0));
    in_.push_back(board.reg[r]);
    if (r == INT1_SRC) board.latched = board.selfTriggers && board.reg[INT1_CFG];
    if (r == CLICK_SRC) board.reg[r] = 0;
  }
  return uint8_t(n);
}
int TwoWire::read() {
  if (in_.empty()) return -1;
  const int v = in_.front();
  in_.erase(in_.begin());
  return v;
}

// ---------------------------------------------------------------- Arduino
uint32_t millis() { return board.ms(); }
void delay(uint32_t ms) { board.us += uint64_t(ms) * 1000; }
void delayMicroseconds(uint32_t us) { board.us += us; }
int digitalRead(uint8_t pin) { return pin == kIntPin ? board.intLevel() : 0; }
uint32_t analogReadMilliVolts(uint8_t) { return uint32_t(board.adcMilliVolts); }
size_t fake_strlcpy(char* dst, const char* src, size_t n) {
  snprintf(dst, n, "%s", src);
  return strlen(src);
}
int HWCDC::read() {
  if (board.input.empty()) return -1;
  const int c = uint8_t(board.input[0]);
  board.input.erase(0, 1);
  return c;
}
void HWCDC::printf(const char* f, ...) {
  char b[400];
  va_list v;
  va_start(v, f);
  vsnprintf(b, sizeof(b), f, v);
  va_end(v);
  board.log += b;
}

// ---------------------------------------------------------------- sleep
esp_err_t gpio_wakeup_enable(gpio_num_t pin, gpio_int_type_t) {
  if (!GPIO_IS_VALID_GPIO(pin)) return ESP_ERR_INVALID_ARG;
  if (board.gpioWakeEnable == ESP_OK) board.gpioArmed = true;
  return board.gpioWakeEnable;
}
esp_err_t gpio_wakeup_disable(gpio_num_t) {
  board.gpioArmed = false;
  return ESP_OK;
}
int gpio_get_level(gpio_num_t pin) { return digitalRead(uint8_t(pin)); }
esp_err_t esp_sleep_disable_wakeup_source(esp_sleep_source_t) {
  board.gpioSource = false;
  board.timerUs = board.deepMask = 0;
  return ESP_OK;
}
esp_err_t esp_sleep_enable_timer_wakeup(uint64_t us) {
  if (board.timerWake == ESP_OK) board.timerUs = us;
  return board.timerWake;
}
esp_err_t esp_sleep_enable_gpio_wakeup() {
  if (board.gpioWakeSource == ESP_OK) board.gpioSource = true;
  return board.gpioWakeSource;
}
esp_err_t esp_deep_sleep_enable_gpio_wakeup(uint64_t mask, esp_deepsleep_gpio_wake_up_mode_t) {
  if (mask & ~0x3FULL) return ESP_ERR_INVALID_ARG;
  if (board.deepSleepWake == ESP_OK) board.deepMask = mask;
  return board.deepSleepWake;
}
bool esp_sleep_is_valid_wakeup_gpio(gpio_num_t pin) { return pin >= 0 && pin <= 5; }
esp_sleep_wakeup_cause_t esp_sleep_get_wakeup_cause() { return esp_sleep_wakeup_cause_t(board.lastCause); }

esp_err_t esp_light_sleep_start() {
  if (board.lightSleepStart != ESP_OK) return board.lightSleepStart;
  if (board.gpioArmed && board.gpioSource && board.intLevel()) return ESP_ERR_INVALID_STATE;  // refused
  ++board.lightSleeps;
  if (board.oddWakeCause >= 0) {
    board.lastCause = board.oddWakeCause;
    return ESP_OK;
  }
  const uint64_t moves = board.movesInMs >= 0 ? uint64_t(board.movesInMs) * 1000 : ~0ULL;
  const bool pinWorks = board.gpioArmed && board.gpioSource;
  if (moves != ~0ULL && (!board.timerUs || moves < board.timerUs)) {
    board.motion();
    if (pinWorks && board.intLevel()) {
      board.us += moves;
      board.lastCause = board.timerHidesPin ? ESP_SLEEP_WAKEUP_TIMER : ESP_SLEEP_WAKEUP_GPIO;
      return ESP_OK;
    }
  }
  if (!board.timerUs) throw fake::SleptForever{};
  board.us += board.timerUs;
  board.lastCause = ESP_SLEEP_WAKEUP_TIMER;
  return ESP_OK;
}
esp_err_t esp_deep_sleep_try_to_start() {
  if (board.deepSleepStart != ESP_OK) return board.deepSleepStart;
  if (board.deepMask && board.intLevel()) return ESP_ERR_INVALID_STATE;
  if (!board.deepMask && !board.timerUs) throw fake::SleptForever{};
  throw fake::DeepSleep{board.deepMask, board.timerUs};
}
void esp_deep_sleep_start() {
  esp_deep_sleep_try_to_start();
  throw fake::SleptForever{};
}
