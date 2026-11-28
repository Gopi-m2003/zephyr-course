#include <errno.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>

#include "our_driver.h"

#define DT_DRV_COMPAT our_driver

LOG_MODULE_REGISTER(our_driver, LOG_LEVEL_INF);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct our_driver_config {
    struct gpio_dt_spec led;
};

struct our_driver_data {
    bool led_on;
    bool inverted;
};

static int our_driver_sample_fetch(const struct device *dev,
                                   enum sensor_channel chan)
{
    const struct our_driver_config *cfg = dev->config;
    struct our_driver_data *data = dev->data;
    int level = data->inverted ? 0 : 1;
    int ret;

    ARG_UNUSED(chan);

    ret = gpio_pin_set_dt(&cfg->led, level);
    if (ret < 0) {
        LOG_ERR("Failed to update LED on sample_fetch (%d)", ret);
        return ret;
    }

    data->led_on = (level != 0);
    LOG_INF("sample_fetch: LED %s (inverted=%d)",
            data->led_on ? "ON" : "OFF", data->inverted);
    return 0;
}

static int our_driver_channel_get(const struct device *dev,
                                  enum sensor_channel chan,
                                  struct sensor_value *val)
{
    const struct our_driver_config *cfg = dev->config;
    struct our_driver_data *data = dev->data;
    int level = data->inverted ? 1 : 0;
    int ret;

    ARG_UNUSED(chan);

    ret = gpio_pin_set_dt(&cfg->led, level);
    if (ret < 0) {
        LOG_ERR("Failed to update LED on channel_get (%d)", ret);
        return ret;
    }

    data->led_on = (level != 0);
    if (val != NULL) {
        val->val1 = data->led_on ? 1 : 0;
        val->val2 = 0;
    }

    LOG_INF("channel_get: LED %s (inverted=%d)",
            data->led_on ? "ON" : "OFF", data->inverted);
    return 0;
}

static DEVICE_API(sensor, our_driver_api) = {
    .sample_fetch = our_driver_sample_fetch,
    .channel_get = our_driver_channel_get,
};

int our_driver_set_inverted(const struct device *dev, bool inverted)
{
    struct our_driver_data *data;

    if (dev == NULL || dev->api != &our_driver_api) {
        return -EINVAL;
    }

    data = dev->data;
    data->inverted = inverted;
    LOG_INF("Custom API: inverted set to %s", inverted ? "true" : "false");
    return 0;
}

static int our_driver_init(const struct device *dev)
{
    const struct our_driver_config *cfg = dev->config;
    struct our_driver_data *data = dev->data;
    int ret;

    if (!gpio_is_ready_dt(&cfg->led)) {
        LOG_ERR("LED GPIO device is not ready");
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(&cfg->led, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) {
        LOG_ERR("Failed to configure LED GPIO (%d)", ret);
        return ret;
    }

    data->led_on = false;
    data->inverted = false;

    LOG_INF("LED sensor driver initialized");
    return 0;
}

#define OUR_DRIVER_INIT(inst)                                                      \
    static struct our_driver_data our_driver_data_##inst;                        \
    static const struct our_driver_config our_driver_config_##inst = {           \
        .led = GPIO_DT_SPEC_INST_GET(inst, gpios),                               \
    };                                                                           \
    DEVICE_DT_INST_DEFINE(inst, our_driver_init, NULL,                           \
                          &our_driver_data_##inst, &our_driver_config_##inst,    \
                          POST_KERNEL, CONFIG_SENSOR_INIT_PRIORITY,              \
                          &our_driver_api);

DT_INST_FOREACH_STATUS_OKAY(OUR_DRIVER_INIT)

#else

int our_driver_set_inverted(const struct device *dev, bool inverted)
{
    ARG_UNUSED(dev);
    ARG_UNUSED(inverted);
    return -ENODEV;
}

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
