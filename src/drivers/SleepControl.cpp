// SPDX-License-Identifier: MIT
#ifdef ARDUINO_ARCH_ESP32
#include "SleepControl.h"

#include <driver/gpio.h>
#include <esp_sleep.h>

namespace nudgling {
namespace sleepcontrol {

bool canWakeFromDeepSleep(int pin) { return pin >= 0 && esp_sleep_is_valid_wakeup_gpio(gpio_num_t(pin)); }

bool lightSleep(int pin, uint32_t maxMs) {
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  if (pin >= 0) {
    gpio_wakeup_enable(gpio_num_t(pin), GPIO_INTR_HIGH_LEVEL);
    esp_sleep_enable_gpio_wakeup();
  }
  if (maxMs) esp_sleep_enable_timer_wakeup(uint64_t(maxMs) * 1000);
  Serial.flush();
  esp_light_sleep_start();
  const bool byPin = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO;
  if (pin >= 0) gpio_wakeup_disable(gpio_num_t(pin));
  return byPin;
}

void deepSleep(int pin) {
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  if (canWakeFromDeepSleep(pin)) {
#if SOC_GPIO_SUPPORT_DEEPSLEEP_WAKEUP
    esp_deep_sleep_enable_gpio_wakeup(1ULL << pin, ESP_GPIO_WAKEUP_GPIO_HIGH);
#elif SOC_PM_SUPPORT_EXT1_WAKEUP
    esp_sleep_enable_ext1_wakeup(1ULL << pin, ESP_EXT1_WAKEUP_ANY_HIGH);
#endif
  }
  Serial.flush();
  esp_deep_sleep_start();
  for (;;) {
  }
}

bool wokeFromDeepSleep() {
  const esp_sleep_wakeup_cause_t c = esp_sleep_get_wakeup_cause();
  return c == ESP_SLEEP_WAKEUP_GPIO || c == ESP_SLEEP_WAKEUP_EXT1;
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
