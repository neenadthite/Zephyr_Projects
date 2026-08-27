#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(motion, LOG_LEVEL_INF);

#define SAMPLE_INTERVAL_MS 200

/* Tilt detection threshold */
#define TILT_THRESHOLD_UMS2 5000000LL

/* Create structure object of the accelerometer, led gpios node*/
static const struct device *accel =
    DEVICE_DT_GET(DT_ALIAS(accel0));

static const struct gpio_dt_spec led =
    GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

/*
 * Convert Zephyr sensor_value to micro m/s^2.
 *
 * Example:
 *  9.654360 m/s^2 -> 9654360
 * -0.598720 m/s^2 -> -598720
 */
static int64_t sensor_value_to_ums2(const struct sensor_value *value)
{
    return ((int64_t)value->val1 * 1000000LL) +
           (int64_t)value->val2;
}

/*
 * Print sensor value correctly, including negative values.
 */
static void print_sensor_value(const char *name,
                               const struct sensor_value *value)
{
    int64_t value_ums2 = sensor_value_to_ums2(value);
    int64_t abs_value = value_ums2 < 0 ? -value_ums2 : value_ums2;

    LOG_INF("%s: %s%lld.%06lld m/s2",
            name,
            value_ums2 < 0 ? "-" : "",
            abs_value / 1000000LL,
            abs_value % 1000000LL);
}

int main(void)
{
    struct sensor_value x;
    struct sensor_value y;
    struct sensor_value z;

    if (!device_is_ready(accel)) {
        LOG_ERR("Accelerometer is not ready");
        return 0;
    }

    if (!gpio_is_ready_dt(&led)) {
        LOG_ERR("LED GPIO is not ready");
        return 0;
    }

    int ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);

    if (ret < 0) {
        LOG_ERR("Failed to configure LED: %d", ret);
        return 0;
    }

    LOG_INF("Motion controlled LED started");

    while (1) {

        ret = sensor_sample_fetch(accel);

        if (ret < 0) {
            LOG_ERR("Failed to fetch accelerometer sample: %d", ret);
            k_sleep(K_MSEC(SAMPLE_INTERVAL_MS));
            continue;
        }

        ret = sensor_channel_get(accel,
                                 SENSOR_CHAN_ACCEL_X,
                                 &x);
        if (ret < 0) {
            LOG_ERR("Failed to read X acceleration");
            continue;
        }

        ret = sensor_channel_get(accel,
                                 SENSOR_CHAN_ACCEL_Y,
                                 &y);
        if (ret < 0) {
            LOG_ERR("Failed to read Y acceleration");
            continue;
        }

        ret = sensor_channel_get(accel,
                                 SENSOR_CHAN_ACCEL_Z,
                                 &z);
        if (ret < 0) {
            LOG_ERR("Failed to read Z acceleration");
            continue;
        }

        int64_t x_ums2 = sensor_value_to_ums2(&x);
        int64_t y_ums2 = sensor_value_to_ums2(&y);

        /*
         * Detect tilt.
         *
         * X-axis has priority when both axes exceed
         * the threshold.
         */
        if (x_ums2 > TILT_THRESHOLD_UMS2) {

            gpio_pin_set_dt(&led, 1);
            LOG_INF("TILT: RIGHT");

        } else if (x_ums2 < -TILT_THRESHOLD_UMS2) {

            gpio_pin_set_dt(&led, 1);
            LOG_INF("TILT: LEFT");

        } else if (y_ums2 > TILT_THRESHOLD_UMS2) {

            gpio_pin_set_dt(&led, 1);
            LOG_INF("TILT: FORWARD");

        } else if (y_ums2 < -TILT_THRESHOLD_UMS2) {

            gpio_pin_set_dt(&led, 1);
            LOG_INF("TILT: BACKWARD");

        } else {

            gpio_pin_set_dt(&led, 0);
            LOG_INF("LEVEL");
        }

        print_sensor_value("X", &x);
        print_sensor_value("Y", &y);
        print_sensor_value("Z", &z);

        k_sleep(K_MSEC(SAMPLE_INTERVAL_MS));
    }

    return 0;
}