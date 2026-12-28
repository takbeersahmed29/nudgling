// SPDX-License-Identifier: MIT
#ifdef ARDUINO_ARCH_ESP32
#include "SleepControl.h"

#include <driver/gpio.h>
#include <esp_sleep.h>

namespace nudgling {
namespace sleepcontrol {

const char* toString(Result r) {
  switch (r) {
    case Result::WokeByPin: return "woken by movement";
    case Result::WokeByTimer: return "woken by the timer";
    case Result::WokeOther: return "woken by something unexpected";
    case Result::Rejected: return "the chip refused to sleep";
    case Result::NoWakeSource: return "no working wake-up source";
  }
  return "?";
}

bool canWakeFromLightSleep(int pin) { return pin >= 0 && GPIO_IS_VALID_GPIO(pin); }
bool canWakeFromDeepSleep(int pin) {
  return canWakeFromLightSleep(pin) && esp_sleep_is_valid_wakeup_gpio(gpio_num_t(pin));
}

namespace {
bool setTimer(uint32_t ms) { return !ms || esp_sleep_enable_timer_wakeup(uint64_t(ms) * 1000) == ESP_OK; }

/// The pin can go high between arming the sensor and falling asleep. The chip then refuses to
/// sleep, but what really happened is that somebody moved the pet.
Result refused(int pin) { return gpio_get_level(gpio_num_t(pin)) ? Result::WokeByPin : Result::Rejected; }
}  // namespace

Result lightSleep(int pin, uint32_t maxMs) {
  if (!canWakeFromLightSleep(pin)) return Result::NoWakeSource;
  const gpio_num_t gpio = gpio_num_t(pin);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  Result result = Result::NoWakeSource;
  if (gpio_wakeup_enable(gpio, GPIO_INTR_HIGH_LEVEL) == ESP_OK && esp_sleep_enable_gpio_wakeup() == ESP_OK &&
      setTimer(maxMs)) {
    Serial.flush();
    if (esp_light_sleep_start() != ESP_OK) {
      result = refused(pin);
    } else {
      const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
      // The sensor holds the pin high until it is read. That settles it if the timer fired too.
      if (cause == ESP_SLEEP_WAKEUP_GPIO || gpio_get_level(gpio))
        result = Result::WokeByPin;
      else
        result = cause == ESP_SLEEP_WAKEUP_TIMER ? Result::WokeByTimer : Result::WokeOther;
    }
  }
  gpio_wakeup_disable(gpio);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  return result;
}

Result deepSleep(int pin, uint32_t maxMs) {
  if (!canWakeFromDeepSleep(pin)) return Result::NoWakeSource;
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
#if SOC_GPIO_SUPPORT_DEEPSLEEP_WAKEUP
  const esp_err_t armed = esp_deep_sleep_enable_gpio_wakeup(1ULL << pin, ESP_GPIO_WAKEUP_GPIO_HIGH);
#elif SOC_PM_SUPPORT_EXT1_WAKEUP
  const esp_err_t armed = esp_sleep_enable_ext1_wakeup(1ULL << pin, ESP_EXT1_WAKEUP_ANY_HIGH);
#else
  const esp_err_t armed = ESP_FAIL;
#endif
  Result result = Result::NoWakeSource;
  if (armed == ESP_OK && setTimer(maxMs)) {
    Serial.flush();
    esp_deep_sleep_try_to_start();  // unlike esp_deep_sleep_start(), this returns if it is refused
    result = refused(pin);
  }
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  return result;
}

Boot bootReason() {
  switch (esp_sleep_get_wakeup_cause()) {
    case ESP_SLEEP_WAKEUP_GPIO:
    case ESP_SLEEP_WAKEUP_EXT1: return Boot::WokeByPin;
    case ESP_SLEEP_WAKEUP_TIMER: return Boot::WokeByTimer;
    default: return Boot::PowerOn;
  }
}

bool usbHostPresent() {
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
  return HWCDC::isPlugged();
#else
  return false;
#endif
}

}  // namespace sleepcontrol
}  // namespace nudgling
#endif
