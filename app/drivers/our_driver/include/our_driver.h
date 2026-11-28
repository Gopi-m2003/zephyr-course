#ifndef OUR_DRIVER_H_
#define OUR_DRIVER_H_

#include <stdbool.h>
#include <zephyr/device.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Set whether the LED output logic is inverted in driver dynamic data.
 *
 * @param dev Pointer to the device structure for the driver instance.
 * @param inverted True to invert LED state on sample_fetch/channel_get, false for normal.
 * @return 0 on success, negative errno on failure.
 */
int our_driver_set_inverted(const struct device *dev, bool inverted);

#ifdef __cplusplus
}
#endif

#endif /* OUR_DRIVER_H_ */
