/*
 * SPDX-FileCopyrightText: 2010-2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

// Pins
#define IR_PIN      GPIO_NUM_27
#define MOSFET_PIN  GPIO_NUM_26

void app_main(void)
{
  // Configure IR sensor input
  gpio_config_t io_conf_in = {
    .pin_bit_mask = (1ULL << IR_PIN),
    .mode = GPIO_MODE_INPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
  };
  gpio_config(&io_conf_in);

  // Configure MOSFET output
  gpio_config_t io_conf_out = {
    .pin_bit_mask = (1ULL << MOSFET_PIN),
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
  };

  // Pump off initially
  gpio_set_level(MOSFET_PIN, 0);

  while(true) {
    int ir_value = gpio_get_level(IR_PIN);
    
    printf("IR Value: %d\n",ir_value);

    vTaskDelay(pdMS_TO_TICKS(50)); // Debounce 50 ms
  }
}
