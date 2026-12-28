#pragma once
#include "../esp_err.h"
typedef int gpio_num_t;
enum gpio_int_type_t { GPIO_INTR_HIGH_LEVEL = 5 };
#define GPIO_IS_VALID_GPIO(pin) ((pin) >= 0 && (pin) <= 21)
esp_err_t gpio_wakeup_enable(gpio_num_t pin, gpio_int_type_t type);
esp_err_t gpio_wakeup_disable(gpio_num_t pin);
int gpio_get_level(gpio_num_t pin);
