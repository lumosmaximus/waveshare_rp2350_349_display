/*
 * LEDs + QMI8658 IMU, streamed as machine-readable CSV for the host visualizer.
 *
 * Wire format, one line per sample:
 *
 *   I,<n>,<ax>,<ay>,<az>,<gx>,<gy>,<gz>,<temp>
 *
 * All values are integers in MILLI-units, so no floating point is needed in
 * firmware (printk with %f would drag in CBPRINTF_FP_SUPPORT):
 *   ax/ay/az   milli-m/s^2   (9784 = 9.784 m/s^2)
 *   gx/gy/gz   milli-rad/s
 *   temp       milli-degC
 *
 * Anything that is not a data line starts with '#', so the host parser can
 * skip banners; Zephyr log output is skipped the same way (it never
 * starts with "I,").
 *
 * Tuning:
 *   SAMPLE_PERIOD_MS - fetch + emit period (20 ms = 50 Hz)
 *   LED_DIV          - toggle LEDs every N samples so they stay visible
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

#define SAMPLE_PERIOD_MS 20
#define LED_DIV          25

static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
static const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(DT_ALIAS(led1), gpios);

#if DT_NODE_EXISTS(DT_ALIAS(imu0))
#define HAVE_IMU 1
static const struct device *const imu = DEVICE_DT_GET(DT_ALIAS(imu0));
#else
#define HAVE_IMU 0
#endif

/* sensor_value is val1 (integer part) + val2 (millionths). Both carry the
 * sign, so this works for negatives too.
 */
static inline int32_t sv_milli(const struct sensor_value *v)
{
	return (v->val1 * 1000) + (v->val2 / 1000);
}

int main(void)
{
	uint32_t count = 0;
	int rc;

	printk("\n# board %s\n", CONFIG_BOARD_TARGET);
	printk("# led0 %s pin %d, led1 %s pin %d\n",
	       led0.port->name, led0.pin, led1.port->name, led1.pin);
	printk("# rate %d ms (%d Hz)\n", SAMPLE_PERIOD_MS, 1000 / SAMPLE_PERIOD_MS);
	printk("# fields I,n,ax,ay,az,gx,gy,gz,temp (milli-units)\n");

	if (!gpio_is_ready_dt(&led0) || !gpio_is_ready_dt(&led1)) {
		printk("# ERROR: a LED gpio port is not ready\n");
		return 0;
	}

	if (gpio_pin_configure_dt(&led0, GPIO_OUTPUT_ACTIVE | GPIO_INPUT)) {
		gpio_pin_configure_dt(&led0, GPIO_OUTPUT_ACTIVE);
	}
	if (gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE | GPIO_INPUT)) {
		gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);
	}

#if HAVE_IMU
	if (!device_is_ready(imu)) {
		printk("# ERROR: IMU %s not ready (I2C bus? address?)\n", imu->name);
	} else {
		printk("# imu %s ready\n", imu->name);
	}
#else
	printk("# ERROR: no imu0 alias in the devicetree\n");
#endif

	while (1) {
		if ((count % LED_DIV) == 0) {
			gpio_pin_toggle_dt(&led0);
			gpio_pin_toggle_dt(&led1);
		}

#if HAVE_IMU
		if (device_is_ready(imu)) {
			struct sensor_value a[3], g[3], t;

			rc = sensor_sample_fetch(imu);
			if (rc == 0) {
				sensor_channel_get(imu, SENSOR_CHAN_ACCEL_XYZ, a);
				sensor_channel_get(imu, SENSOR_CHAN_GYRO_XYZ, g);
				sensor_channel_get(imu, SENSOR_CHAN_DIE_TEMP, &t);

				printk("I,%u,%d,%d,%d,%d,%d,%d,%d\n", count,
				       sv_milli(&a[0]), sv_milli(&a[1]), sv_milli(&a[2]),
				       sv_milli(&g[0]), sv_milli(&g[1]), sv_milli(&g[2]),
				       sv_milli(&t));
			} else {
				printk("# fetch failed (%d)\n", rc);
			}
		}
#endif
		count++;
		k_msleep(SAMPLE_PERIOD_MS);
	}

	return 0;
}
