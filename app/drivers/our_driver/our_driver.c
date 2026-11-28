#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>

#define DT_DRV_COMPAT our_driver

LOG_MODULE_REGISTER(our_driver, LOG_LEVEL_INF);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct our_driver_config {
    struct gpio_dt_spec led;
};

struct our_driver_data {
    bool led_on;
};

static int our_driver_sample_fetch(const struct device *dev,
                                   enum sensor_channel chan)
{
    const struct our_driver_config *cfg = dev->config;
    struct our_driver_data *data = dev->data;
    int ret;

    ARG_UNUSED(chan);

    ret = gpio_pin_set_dt(&cfg->led, 1);
    if (ret < 0) {
        LOG_ERR("Failed to turn on LED (%d)", ret);
        return ret;
    }

    data->led_on = true;
    LOG_INF("sample_fetch: LED ON");
    return 0;
}

static int our_driver_channel_get(const struct device *dev,
                                  enum sensor_channel chan,
                                  struct sensor_value *val)
{
    const struct our_driver_config *cfg = dev->config;
    struct our_driver_data *data = dev->data;
    int ret;

    ARG_UNUSED(chan);

    ret = gpio_pin_set_dt(&cfg->led, 0);
    if (ret < 0) {
        LOG_ERR("Failed to turn off LED (%d)", ret);
        return ret;
    }

    data->led_on = false;
    if (val != NULL) {
        val->val1 = 0;
        val->val2 = 0;
    }

    LOG_INF("channel_get: LED OFF");
    return 0;
}

static DEVICE_API(sensor, our_driver_api) = {
    .sample_fetch = our_driver_sample_fetch,
    .channel_get = our_driver_channel_get,
};

static int our_driver_init(const struct device *dev)
{
    const struct our_driver_config *cfg = dev->config;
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

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
