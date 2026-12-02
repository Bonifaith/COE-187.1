#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>

#define ZEPHYR_USER_NODE DT_PATH(zephyr_user)
#define ECHO_TIMEOUT_US  30000U

static const struct gpio_dt_spec trig_gpio = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, trig_gpios);
static const struct gpio_dt_spec echo_gpio = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, echo_gpios);

int main(void) {
    if (!gpio_is_ready_dt(&trig_gpio) || !gpio_is_ready_dt(&echo_gpio)) {
        printk("Error: Ultrasonic GPIO devices not ready\n");
        return 0;
    }

    gpio_pin_configure_dt(&trig_gpio, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&echo_gpio, GPIO_INPUT);

    const uint32_t timeout_cycles = k_us_to_cyc_ceil32(ECHO_TIMEOUT_US);

    while (1) {
        /* Send 10 us HIGH pulse on TRIG */
        gpio_pin_set_dt(&trig_gpio, 1);
        k_busy_wait(10);
        gpio_pin_set_dt(&trig_gpio, 0);

        /* Wait for ECHO pin to go HIGH */
        uint32_t wait_start = k_cycle_get_32();
        while (gpio_pin_get_dt(&echo_gpio) == 0) {
            if ((k_cycle_get_32() - wait_start) > timeout_cycles) {
                printk("Timeout waiting for echo pulse\n");
                goto next_sample;
            }
        }

        /* Measure duration while ECHO stays HIGH */
        uint32_t echo_start = k_cycle_get_32();
        while (gpio_pin_get_dt(&echo_gpio) == 1) {
            if ((k_cycle_get_32() - echo_start) > timeout_cycles) {
                printk("Out of range (> 400 cm)\n");
                goto next_sample;
            }
        }

        uint32_t echo_cycles = k_cycle_get_32() - echo_start;
        uint32_t pulse_us = k_cyc_to_us_near32(echo_cycles);
        uint32_t distance_mm = (pulse_us * 10U) / 58U;

        printk("Distance: %u.%u cm (pulse: %u us)\n",
               distance_mm / 10U, distance_mm % 10U, pulse_us);

next_sample:
        k_sleep(K_MSEC(500));
    }

    return 0;
}