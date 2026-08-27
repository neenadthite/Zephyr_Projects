#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(motion, LOG_LEVEL_INF);

//Create structure object of the accelerometer node
static const struct device *accel =
    DEVICE_DT_GET(DT_ALIAS(accel0));

int main(void)
{
    struct sensor_value x;
    struct sensor_value y;
    struct sensor_value z;

    //Check if device is ready
    if (!device_is_ready(accel)) {
        LOG_ERR("Accelerometer device is not ready");
        return 0;
    }

    LOG_INF("LSM303AGR accelerometer ready");

    while (1) {
        //Read accelerometer value
        int ret = sensor_sample_fetch(accel);

        if (ret < 0) {
            LOG_ERR("Failed to fetch accelerometer sample: %d", ret);
            k_sleep(K_MSEC(500));
            continue;
        }
        
        sensor_channel_get(accel, SENSOR_CHAN_ACCEL_X, &x);
        sensor_channel_get(accel, SENSOR_CHAN_ACCEL_Y, &y);
        sensor_channel_get(accel, SENSOR_CHAN_ACCEL_Z, &z);

        LOG_INF("X: %d.%06d m/s2 | Y: %d.%06d m/s2 | Z: %d.%06d m/s2",
                x.val1, x.val2,
                y.val1, y.val2,
                z.val1, z.val2);

        k_sleep(K_MSEC(500));
    }

    return 0;
}