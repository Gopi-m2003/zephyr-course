#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "our_driver.h"

//#define SLEEP_TIME_MS 1000 //This variable is replaced by the kconfig.

/* The devicetree node identifier for the "led0" alias. */
//#define LED_NODE DT_ALIAS(led0)   //This is the default alias for the user led "led0" in this board.
//#define LED_NODE DT_NODELABEL(red_led_0) //changing the node label to red_led_0 with the help of  devicetree but in this board there is only one user led "led0".

//#define LED_NODE DT_PATH(leds, ;led_1)  PATH : /leds/led_1  //changing the node label to blue_led_1 with the help of devicetree but in this board there is only one user led "led0".

//#define LED_NODE DT_ALIAS(app_led)  //This is added in the devicetree overlay (app.overlay) file to change the alias to app_led with the help of devicetree.

#if !DT_NODE_EXISTS(DT_NODELABEL(our_driver))
#define LED_NODE DT_ALIAS(led0)

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED_NODE, gpios);
#endif

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

int main(void)
{
#if DT_NODE_EXISTS(DT_NODELABEL(our_driver))
    const struct device *led_sensor = DEVICE_DT_GET(DT_NODELABEL(our_driver));
    struct sensor_value val;

    if (!device_is_ready(led_sensor)) {
        LOG_ERR("LED sensor device not ready");
        return 0;
    }

    LOG_INF("Hello World! Application started on custom board.");

    if (our_driver_set_inverted(led_sensor, true) < 0) {
        LOG_ERR("Failed to set LED inversion via custom API");
        return 0;
    }

    while (1) {
        if (sensor_sample_fetch(led_sensor) < 0) {
            return 0;
        }
        k_msleep(CONFIG_APP_HEARTBEAT_PERIOD_MS);

        if (sensor_channel_get(led_sensor, SENSOR_CHAN_ALL, &val) < 0) {
            return 0;
        }
        k_msleep(CONFIG_APP_HEARTBEAT_PERIOD_MS);
    }
#else
    bool led_state = true;

    if (!gpio_is_ready_dt(&led)) return 0;

    if (gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE) < 0) return 0;

    //LOG_INF("Hello Guys, This project is developed by Gopi");
    LOG_INF("Hello World! Application started on custom board.");
    //LOG_INF("Board Initialized");

    while (1) {
        if (gpio_pin_toggle_dt(&led) < 0) return 0;

        led_state = !led_state;
        LOG_INF("LED state: %s", led_state ? "ON" : "OFF");
        //k_msleep(SLEEP_TIME_MS); //kconfig variable is added.
        //k_msleep(CONFIG_LED_BLINK_SLEEP_TIME_MS); //New kconfig variable is added for the lecture 4, for the led sleep duration.
        k_msleep(CONFIG_APP_HEARTBEAT_PERIOD_MS);
    }
#endif
    return 0;
}



