#ifndef SIM_DRIVER_RTC_IO_H
#define SIM_DRIVER_RTC_IO_H
#include "esp_err.h"
#include "driver/gpio.h"
typedef enum { RTC_GPIO_MODE_INPUT_ONLY, RTC_GPIO_MODE_OUTPUT_ONLY, RTC_GPIO_MODE_INPUT_OUTPUT, RTC_GPIO_MODE_DISABLED } rtc_gpio_mode_t;
inline esp_err_t rtc_gpio_init(gpio_num_t) { return ESP_OK; }
inline esp_err_t rtc_gpio_deinit(gpio_num_t) { return ESP_OK; }
inline esp_err_t rtc_gpio_set_direction(gpio_num_t, rtc_gpio_mode_t) { return ESP_OK; }
inline esp_err_t rtc_gpio_pullup_en(gpio_num_t) { return ESP_OK; }
inline esp_err_t rtc_gpio_pullup_dis(gpio_num_t) { return ESP_OK; }
inline esp_err_t rtc_gpio_pulldown_en(gpio_num_t) { return ESP_OK; }
inline esp_err_t rtc_gpio_pulldown_dis(gpio_num_t) { return ESP_OK; }
inline esp_err_t rtc_gpio_hold_en(gpio_num_t) { return ESP_OK; }
inline esp_err_t rtc_gpio_hold_dis(gpio_num_t) { return ESP_OK; }
#endif
