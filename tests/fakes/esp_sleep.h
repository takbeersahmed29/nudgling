#pragma once
#include <stdint.h>

#include "driver/gpio.h"
#define SOC_GPIO_SUPPORT_DEEPSLEEP_WAKEUP 1
typedef enum {
  ESP_SLEEP_WAKEUP_UNDEFINED,
  ESP_SLEEP_WAKEUP_ALL,
  ESP_SLEEP_WAKEUP_EXT0,
  ESP_SLEEP_WAKEUP_EXT1,
  ESP_SLEEP_WAKEUP_TIMER,
  ESP_SLEEP_WAKEUP_TOUCHPAD,
  ESP_SLEEP_WAKEUP_ULP,
  ESP_SLEEP_WAKEUP_GPIO,
  ESP_SLEEP_WAKEUP_UART,
} esp_sleep_wakeup_cause_t;
typedef esp_sleep_wakeup_cause_t esp_sleep_source_t;
enum esp_deepsleep_gpio_wake_up_mode_t { ESP_GPIO_WAKEUP_GPIO_LOW, ESP_GPIO_WAKEUP_GPIO_HIGH };
esp_err_t esp_sleep_disable_wakeup_source(esp_sleep_source_t);
esp_err_t esp_sleep_enable_timer_wakeup(uint64_t us);
esp_err_t esp_sleep_enable_gpio_wakeup();
esp_err_t esp_deep_sleep_enable_gpio_wakeup(uint64_t mask, esp_deepsleep_gpio_wake_up_mode_t);
bool esp_sleep_is_valid_wakeup_gpio(gpio_num_t pin);
esp_err_t esp_light_sleep_start();
esp_err_t esp_deep_sleep_try_to_start();
[[noreturn]] void esp_deep_sleep_start();
esp_sleep_wakeup_cause_t esp_sleep_get_wakeup_cause();
