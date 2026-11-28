/* SPDX-License-Identifier: Apache-2.0 */
/*
 * sensorroot_shell.c
 * Shell commands for the LED-based sensor driver (our_driver).
 *
 * Usage (via UART shell):
 *   sensorroot fetch          -- calls sensor_sample_fetch() -> turns LED ON
 *   sensorroot read           -- calls sensor_channel_get()  -> turns LED OFF, prints result
 *   sensorroot info           -- prints device name and ready state
 *   sensorroot set <0|1>      -- calls our_driver_set_inverted(): 0=normal, 1=inverted
 */

#include <errno.h>
#include <stdlib.h>
#include <zephyr/kernel.h>
#include <zephyr/shell/shell.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>

#include "our_driver.h"

LOG_MODULE_REGISTER(sensorroot_shell, LOG_LEVEL_INF);

/* Get the device from devicetree at build time */
#if DT_NODE_EXISTS(DT_NODELABEL(our_driver))
#define SENSOR_DEV DEVICE_DT_GET(DT_NODELABEL(our_driver))
#else
#define SENSOR_DEV NULL
#endif

/* ---------- fetch subcommand ---------- */
static int cmd_fetch(const struct shell *sh, size_t argc, char **argv)
{
    ARG_UNUSED(argc);
    ARG_UNUSED(argv);

#if DT_NODE_EXISTS(DT_NODELABEL(our_driver))
    const struct device *dev = SENSOR_DEV;
    int ret;

    if (!device_is_ready(dev)) {
        shell_error(sh, "LED sensor device not ready");
        return -ENODEV;
    }

    ret = sensor_sample_fetch(dev);
    if (ret < 0) {
        shell_error(sh, "sensor_sample_fetch failed (%d)", ret);
        return ret;
    }

    shell_print(sh, "fetch: OK (LED ON)");
    return 0;
#else
    shell_error(sh, "our_driver node not found in devicetree");
    return -ENODEV;
#endif
}

/* ---------- read subcommand ---------- */
static int cmd_read(const struct shell *sh, size_t argc, char **argv)
{
    ARG_UNUSED(argc);
    ARG_UNUSED(argv);

#if DT_NODE_EXISTS(DT_NODELABEL(our_driver))
    const struct device *dev = SENSOR_DEV;
    struct sensor_value val;
    int ret;

    if (!device_is_ready(dev)) {
        shell_error(sh, "LED sensor device not ready");
        return -ENODEV;
    }

    ret = sensor_channel_get(dev, SENSOR_CHAN_ALL, &val);
    if (ret < 0) {
        shell_error(sh, "sensor_channel_get failed (%d)", ret);
        return ret;
    }

    /* val.val1 carries LED logical state (0=OFF, 1=ON after inversion) */
    shell_print(sh, "read: val1=%d val2=%d (LED %s)",
                val.val1, val.val2,
                val.val1 ? "ON" : "OFF");
    return 0;
#else
    shell_error(sh, "our_driver node not found in devicetree");
    return -ENODEV;
#endif
}

/* ---------- info subcommand ---------- */
static int cmd_info(const struct shell *sh, size_t argc, char **argv)
{
    ARG_UNUSED(argc);
    ARG_UNUSED(argv);

#if DT_NODE_EXISTS(DT_NODELABEL(our_driver))
    const struct device *dev = SENSOR_DEV;
    bool ready = device_is_ready(dev);

    shell_print(sh, "Device name : %s", dev->name);
    shell_print(sh, "Ready state : %s", ready ? "ready" : "NOT ready");
    return 0;
#else
    shell_error(sh, "our_driver node not found in devicetree");
    return -ENODEV;
#endif
}

/* ---------- set subcommand (custom extension API) ---------- */
static int cmd_set(const struct shell *sh, size_t argc, char **argv)
{
    /*
     * SHELL_CMD_ARG already rejects calls with wrong argc,
     * but we validate the value range here explicitly.
     */
    ARG_UNUSED(argc);   /* guaranteed >= 2 by SHELL_CMD_ARG */

#if DT_NODE_EXISTS(DT_NODELABEL(our_driver))
    const struct device *dev = SENSOR_DEV;
    char *endptr;
    long val;
    int ret;

    /* Parse the argument */
    val = strtol(argv[1], &endptr, 10);

    /* Reject non-numeric input */
    if (*endptr != '\0') {
        shell_error(sh, "Invalid argument '%s': expected 0 or 1", argv[1]);
        return -EINVAL;
    }

    /* Validate range: only 0 (normal) or 1 (inverted) */
    if (val != 0 && val != 1) {
        shell_error(sh, "Out of range: '%ld' — must be 0 (normal) or 1 (inverted)", val);
        return -EINVAL;
    }

    if (!device_is_ready(dev)) {
        shell_error(sh, "LED sensor device not ready");
        return -ENODEV;
    }

    ret = our_driver_set_inverted(dev, (bool)val);
    if (ret < 0) {
        shell_error(sh, "our_driver_set_inverted failed (%d)", ret);
        return ret;
    }

    shell_print(sh, "set: inverted=%ld (%s)",
                val, val ? "LED logic inverted" : "LED logic normal");
    return 0;
#else
    ARG_UNUSED(argv);
    shell_error(sh, "our_driver node not found in devicetree");
    return -ENODEV;
#endif
}

/* ---------- Register subcommands and root command ---------- */
SHELL_STATIC_SUBCMD_SET_CREATE(sensorroot_cmds,
    SHELL_CMD(fetch, NULL, "Call sensor_sample_fetch (turns LED ON)", cmd_fetch),
    SHELL_CMD(read,  NULL, "Call sensor_channel_get and print result", cmd_read),
    SHELL_CMD(info,  NULL, "Print device name and ready state", cmd_info),
    /* set requires exactly 1 mandatory argument: 0 (normal) or 1 (inverted) */
    SHELL_CMD_ARG(set, NULL,
                  "Set LED inversion via custom API: sensorroot set <0|1>",
                  cmd_set,
                  2,   /* mandatory: cmd name + 1 arg */
                  0),  /* no optional args */
    SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(sensorroot, &sensorroot_cmds,
                   "LED sensor driver shell commands", NULL);
