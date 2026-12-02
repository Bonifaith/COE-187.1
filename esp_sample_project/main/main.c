#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "esp_log.h"

// Match these two numbers to the pins you wired on your ESP32:
// Use GPIO_NUM_14 & GPIO_NUM_27 if wired to G14/G27, or GPIO_NUM_18 & GPIO_NUM_19 if wired to G18/G19
#define TRIG_GPIO        GPIO_NUM_14
#define ECHO_GPIO        GPIO_NUM_27
#define ECHO_TIMEOUT_US  30000

static const char *TAG = "HC_SR04";

static void ultrasonic_init(void) {
    gpio_reset_pin(TRIG_GPIO);
    gpio_set_direction(TRIG_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(TRIG_GPIO, 0);

    gpio_reset_pin(ECHO_GPIO);
    gpio_set_direction(ECHO_GPIO, GPIO_MODE_INPUT);
}

static float measure_distance_cm(void) {
    gpio_set_level(TRIG_GPIO, 0);
    esp_rom_delay_us(2);
    gpio_set_level(TRIG_GPIO, 1);
    esp_rom_delay_us(10);
    gpio_set_level(TRIG_GPIO, 0);

    int64_t wait_start = esp_timer_get_time();
    while (gpio_get_level(ECHO_GPIO) == 0) {
        if ((esp_timer_get_time() - wait_start) > ECHO_TIMEOUT_US) {
            return -1.0f;
        }
    }

    int64_t echo_start = esp_timer_get_time();
    while (gpio_get_level(ECHO_GPIO) == 1) {
        if ((esp_timer_get_time() - echo_start) > ECHO_TIMEOUT_US) {
            return -2.0f;
        }
    }

    int64_t pulse_us = esp_timer_get_time() - echo_start;
    return (float)pulse_us / 58.0f;
}

void app_main(void) {
    ultrasonic_init();

    while (1) {
        float distance = measure_distance_cm();

        if (distance == -1.0f) {
            ESP_LOGW(TAG, "Timeout waiting for echo pulse");
        } else if (distance == -2.0f) {
            ESP_LOGW(TAG, "Out of range (> 400 cm)");
        } else {
            ESP_LOGI(TAG, "Distance: %.2f cm", distance);
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}