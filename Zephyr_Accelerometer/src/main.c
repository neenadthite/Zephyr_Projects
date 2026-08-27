#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(motion, LOG_LEVEL_INF);

#define SAMPLE_INTERVAL_MS 200

/* Tilt detection threshold = 5 m/s^2 */
#define TILT_THRESHOLD_UMS2 5000000LL

/* 
 * LED mapping from stm32f411e_disco.dts:
 *
 * led0 -> orange
 * led1 -> green
 * led2 -> red
 * led3 -> blue
 */

/* Create structure object of the accelerometer, led gpios node*/
static const struct device *accel =
    DEVICE_DT_GET(DT_ALIAS(accel0));

static const struct gpio_dt_spec led_orange =
    GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

static const struct gpio_dt_spec led_green =
    GPIO_DT_SPEC_GET(DT_ALIAS(led1), gpios);

static const struct gpio_dt_spec led_red =
    GPIO_DT_SPEC_GET(DT_ALIAS(led2), gpios);

static const struct gpio_dt_spec led_blue =
    GPIO_DT_SPEC_GET(DT_ALIAS(led3), gpios);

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
 * Turn all LEDs OFF.
 */
static void leds_off(void)
{
    gpio_pin_set_dt(&led_orange, 0);
    gpio_pin_set_dt(&led_green, 0);
    gpio_pin_set_dt(&led_red, 0);
    gpio_pin_set_dt(&led_blue, 0);
}

/*
 * Turn on exactly one LED.
 */
static void show_direction(int direction)
{
    leds_off();
    switch (direction) {
    case 1:
        /* LEFT */
        gpio_pin_set_dt(&led_orange, 1);
        LOG_INF("TILT: LEFT -> ORANGE");
        break;

    case 2:
        /* RIGHT */
        gpio_pin_set_dt(&led_green, 1);
        LOG_INF("TILT: RIGHT -> GREEN");
        break;

    case 3:
        /* FORWARD */
        gpio_pin_set_dt(&led_red, 1);
        LOG_INF("TILT: FORWARD -> RED");
        break;

    case 4:
        /* BACKWARD */
        gpio_pin_set_dt(&led_blue, 1);
        LOG_INF("TILT: BACKWARD -> BLUE");
        break;

    default:
        /* LEVEL */
        LOG_INF("LEVEL -> ALL OFF");
        break;
    }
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

    /*
     * Check LEDs.
     */
    if (!gpio_is_ready_dt(&led_orange) ||
        !gpio_is_ready_dt(&led_green) ||
        !gpio_is_ready_dt(&led_red) ||
        !gpio_is_ready_dt(&led_blue)) {

        LOG_ERR("One or more LED GPIOs are not ready");
        return 0;
    }

    /*
     * Configure all LEDs as outputs.
     */
    gpio_pin_configure_dt(&led_orange, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&led_green, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&led_red, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&led_blue, GPIO_OUTPUT_INACTIVE);

    leds_off();

    LOG_INF("4-direction motion LED controller started");
    while (1) {

        /*
         * Fetch latest accelerometer sample.
         */
        int ret = sensor_sample_fetch(accel);

        if (ret < 0) {
            LOG_ERR("Failed to fetch accelerometer sample: %d", ret);
            k_sleep(K_MSEC(SAMPLE_INTERVAL_MS));
            continue;
        }

        /*
         * Read X axis.
         */
        ret = sensor_channel_get(accel, SENSOR_CHAN_ACCEL_X, &x);

        if (ret < 0) {
            LOG_ERR("Failed to read X acceleration");
            continue;
        }

        /*
         * Read Y axis.
         */
        ret = sensor_channel_get(accel, SENSOR_CHAN_ACCEL_Y, &y);
        if (ret < 0) {
            LOG_ERR("Failed to read Y acceleration");
            continue;
        }

        /*
         * Read Z axis.
         */
        ret = sensor_channel_get(accel, SENSOR_CHAN_ACCEL_Z, &z);
        if (ret < 0) {
            LOG_ERR("Failed to read Z acceleration");
            continue;
        }

        int64_t x_ums2 = sensor_value_to_ums2(&x);
        int64_t y_ums2 = sensor_value_to_ums2(&y);

        /*
         * Detect direction.
         *
         * X axis has priority over Y axis.
         */
        if (x_ums2 > TILT_THRESHOLD_UMS2) {
            show_direction(2);      /* RIGHT */
        } else if (x_ums2 < -TILT_THRESHOLD_UMS2) {
            show_direction(1);      /* LEFT */
        } else if (y_ums2 > TILT_THRESHOLD_UMS2) {
            show_direction(3);      /* FORWARD */
        } else if (y_ums2 < -TILT_THRESHOLD_UMS2) {
            show_direction(4);      /* BACKWARD */
        } else {
            show_direction(0);      /* LEVEL */
        }

        k_sleep(K_MSEC(SAMPLE_INTERVAL_MS));
    }

    return 0;
}