// SPDX-License-Identifier: GPL-2.0
/*
 * airpi-gpio-fan: software-PWM fan driver for AirPi AP3000M (16GB eMMC ver.)
 *
 * Rewritten for modern kernels (6.6+ / 6.12 / 6.18):
 *  - GPIO descriptor API (no legacy gpio_request integer interface)
 *  - hrtimer based 1 kHz soft PWM
 *  - duty 0 / 255 are steady states: timer stopped, no busy loop
 *  - failsafe default duty so the fan spins before userspace daemon starts
 *
 * Userspace interface:
 *   /sys/kernel/airpi_fan/duty_cycle   read/write 0-255
 *
 * Module parameters:
 *   gpio=<n>        global GPIO number of the fan PWM pin.
 *                   483 on old MWRT (5.4) kernels, 540 reported on new
 *                   kernels -- the difference is the gpiochip base offset.
 *                   Confirm on the target before loading, see README.
 *   duty=<0-255>    initial duty cycle (default 128 = 50% failsafe)
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/gpio/consumer.h>
#include <linux/gpio.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/mutex.h>
#include <linux/atomic.h>
#include <linux/version.h>

#define PWM_PERIOD_NS	1000000LL	/* 1 ms -> 1 kHz */

static int gpio_nr = 540;
module_param_named(gpio, gpio_nr, int, 0444);
MODULE_PARM_DESC(gpio, "Global GPIO number of fan PWM pin (483 old kernel / 540 new kernel)");

static int init_duty = 128;
module_param_named(duty, init_duty, int, 0444);
MODULE_PARM_DESC(duty, "Initial duty cycle 0-255 (default 128 failsafe)");

static struct gpio_desc *fan_gpiod;
static struct hrtimer pwm_timer;
static atomic_t duty_cycle = ATOMIC_INIT(128);
static atomic_t pin_high = ATOMIC_INIT(0);
static DEFINE_MUTEX(duty_lock);
static struct kobject *fan_kobj;

static ktime_t on_time_ns(int duty)
{
	return ktime_set(0, PWM_PERIOD_NS * duty / 255);
}

static ktime_t off_time_ns(int duty)
{
	return ktime_set(0, PWM_PERIOD_NS * (255 - duty) / 255);
}

/*
 * Apply a duty cycle. Caller holds duty_lock.
 * 0 and 255 stop the timer entirely (steady low/high, no busy loop).
 */
static void apply_duty_locked(int duty)
{
	hrtimer_cancel(&pwm_timer);
	atomic_set(&duty_cycle, duty);

	if (duty <= 0) {
		gpiod_set_value(fan_gpiod, 0);
		atomic_set(&pin_high, 0);
		return;
	}
	if (duty >= 255) {
		gpiod_set_value(fan_gpiod, 1);
		atomic_set(&pin_high, 1);
		return;
	}
	gpiod_set_value(fan_gpiod, 1);
	atomic_set(&pin_high, 1);
	hrtimer_start(&pwm_timer, on_time_ns(duty), HRTIMER_MODE_REL);
}

static enum hrtimer_restart pwm_timer_fn(struct hrtimer *timer)
{
	int duty = atomic_read(&duty_cycle);

	if (duty <= 0 || duty >= 255)
		return HRTIMER_NORESTART;	/* steady state, stay stopped */

	if (atomic_read(&pin_high)) {
		gpiod_set_value(fan_gpiod, 0);
		atomic_set(&pin_high, 0);
		hrtimer_forward_now(timer, off_time_ns(duty));
	} else {
		gpiod_set_value(fan_gpiod, 1);
		atomic_set(&pin_high, 1);
		hrtimer_forward_now(timer, on_time_ns(duty));
	}
	return HRTIMER_RESTART;
}

static ssize_t duty_cycle_show(struct kobject *kobj,
			       struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", atomic_read(&duty_cycle));
}

static ssize_t duty_cycle_store(struct kobject *kobj,
				struct kobj_attribute *attr,
				const char *buf, size_t count)
{
	unsigned int val;
	int ret;

	ret = kstrtouint(buf, 10, &val);
	if (ret)
		return ret;
	if (val > 255)
		return -EINVAL;

	mutex_lock(&duty_lock);
	apply_duty_locked(val);
	mutex_unlock(&duty_lock);
	return count;
}

static struct kobj_attribute duty_attr =
	__ATTR(duty_cycle, 0644, duty_cycle_show, duty_cycle_store);

static int __init airpi_fan_init(void)
{
	int ret;

	if (init_duty < 0 || init_duty > 255)
		return -EINVAL;

	fan_gpiod = gpio_to_desc(gpio_nr);
	if (!fan_gpiod) {
		pr_err("airpi-gpio-fan: gpio %d not found\n", gpio_nr);
		return -ENODEV;
	}
	ret = gpiod_direction_output(fan_gpiod, 1);
	if (ret) {
		pr_err("airpi-gpio-fan: cannot claim gpio %d: %d\n",
		       gpio_nr, ret);
		return ret;
	}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 13, 0)
	/* hrtimer_init() was removed; hrtimer_setup() sets the callback too. */
	hrtimer_setup(&pwm_timer, pwm_timer_fn, CLOCK_MONOTONIC,
		      HRTIMER_MODE_REL);
#else
	hrtimer_init(&pwm_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	pwm_timer.function = pwm_timer_fn;
#endif

	fan_kobj = kobject_create_and_add("airpi_fan", kernel_kobj);
	if (!fan_kobj) {
		ret = -ENOMEM;
		goto err_gpio;
	}
	ret = sysfs_create_file(fan_kobj, &duty_attr.attr);
	if (ret)
		goto err_kobj;

	mutex_lock(&duty_lock);
	apply_duty_locked(init_duty);	/* failsafe spin-up immediately */
	mutex_unlock(&duty_lock);

	pr_info("airpi-gpio-fan: gpio=%d duty=%d (soft PWM 1kHz)\n",
		gpio_nr, init_duty);
	return 0;

err_kobj:
	kobject_put(fan_kobj);
err_gpio:
	gpiod_direction_input(fan_gpiod);
	return ret;
}

static void __exit airpi_fan_exit(void)
{
	sysfs_remove_file(fan_kobj, &duty_attr.attr);
	kobject_put(fan_kobj);
	hrtimer_cancel(&pwm_timer);
	/* Leave the fan at failsafe speed rather than stopping it. */
	gpiod_direction_output(fan_gpiod, 1);
}

module_init(airpi_fan_init);
module_exit(airpi_fan_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("AirPi fancontrol rewrite");
MODULE_DESCRIPTION("Software PWM fan driver for AirPi AP3000M");
