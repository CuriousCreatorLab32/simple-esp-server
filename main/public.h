#pragma once
#include <string.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "freertos/idf_additions.h"
#include "driver/gpio.h"
#include "soc/gpio_num.h"
#include "esp_err.h"
#include "freertos/projdefs.h"
#include "esp_wifi.h"

constexpr gpio_num_t led_pin = GPIO_NUM_2;

void http_serve(void*);
