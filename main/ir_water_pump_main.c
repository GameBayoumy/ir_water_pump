#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "hal/gpio_types.h"

// Pins
#define IR_PIN      GPIO_NUM_27
#define MOSFET_PIN  GPIO_NUM_26
#define BUTTON_PIN  GPIO_NUM_0
#define LED_PIN     GPIO_NUM_2

// LEDC config
#define LEDC_TIMER LEDC_TIMER_0
#define LEDC_MODE LEDC_LOW_SPEED_MODE
#define LEDC_CHANNEL LEDC_CHANNEL_0
#define LEDC_DUTY_RES LEDC_TIMER_13_BIT
#define LEDC_FREQUENCY 1000

void blink_led(int count) {
    for(int i = 0; i < count; i++) {
        gpio_set_level(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(200));
        gpio_set_level(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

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

  // Configure button input
  gpio_config_t io_conf_button = {
    .pin_bit_mask = (1ULL << BUTTON_PIN),
    .mode = GPIO_MODE_INPUT,
    .pull_up_en = GPIO_PULLUP_ENABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
  };
  gpio_config(&io_conf_button);

  // Configure LED output
  gpio_config_t io_conf_led = {
    .pin_bit_mask = (1ULL << LED_PIN),
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
  };
  gpio_config(&io_conf_led);

  // Configure LEDC timer
  ledc_timer_config_t ledc_timer = {
    .speed_mode = LEDC_MODE,
    .timer_num = LEDC_TIMER,
    .duty_resolution = LEDC_DUTY_RES,
    .freq_hz = LEDC_FREQUENCY,
    .clk_cfg = LEDC_AUTO_CLK
  };
  ledc_timer_config(&ledc_timer);

  // Configure LEDC channel
  ledc_channel_config_t ledc_channel = {
    .speed_mode = LEDC_MODE,
    .channel = LEDC_CHANNEL,
    .timer_sel = LEDC_TIMER,
    .intr_type = LEDC_INTR_DISABLE,
    .gpio_num = MOSFET_PIN,
    .duty = 0,
    .hpoint = 0
  };
  ledc_channel_config(&ledc_channel);

  // Variables for power control
  int power_level = 4;  // Start at 100% (0-4 for 0%,25%,50%,75%,100%)
  uint32_t power_levels[5] = {0, 2048, 4096, 6144, 8191};  // PWM duties for 0%,25%,50%,75%,100%
  bool button_pressed = false;

  TickType_t pump_start_time = 0;
  const TickType_t max_pump_time = pdMS_TO_TICKS(10000); // Run 10s max

  while(true) {
    int ir_value = gpio_get_level(IR_PIN);
    int button_value = gpio_get_level(BUTTON_PIN);

    // Button press detection
    if (button_value == 0 && !button_pressed) {  // Button pressed (low)
        button_pressed = true;
        power_level = (power_level + 1) % 5;
        printf("Power level: %d%%\n", power_level * 25);
        blink_led(power_level);  // Blink 0-4 times for levels 0-4
    } else if (button_value == 1) {
        button_pressed = false;
    }

    if (ir_value == 0) {
        if (pump_start_time == 0) {  // Pump was off
            ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, power_levels[power_level]);
            ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
            pump_start_time = xTaskGetTickCount();
        } else if ((xTaskGetTickCount() - pump_start_time) > max_pump_time) {
            ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, 0);
            ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
            pump_start_time = 0;
        }
    } else {
        ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, 0);
        ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
        pump_start_time = 0;
    }

    vTaskDelay(pdMS_TO_TICKS(50)); // Debounce 50 ms
  }
}
