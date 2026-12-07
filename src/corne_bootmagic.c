#include <pico/bootrom.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>

#if defined(CONFIG_SHIELD_CORNE_CHOC_PRO_WIRED_LEFT)
#define CORNE_BOOT_PIN 20
#elif defined(CONFIG_SHIELD_CORNE_CHOC_PRO_WIRED_RIGHT)
#define CORNE_BOOT_PIN 9
#else
#error "Corne shield required"
#endif

static int corne_bootmagic_init(void)
{
	const struct device *gpio = DEVICE_DT_GET(DT_NODELABEL(gpio0));

	if (!device_is_ready(gpio) ||
	    gpio_pin_configure(gpio, CORNE_BOOT_PIN, GPIO_INPUT | GPIO_PULL_UP) != 0) {
		return 0;
	}

	k_busy_wait(10000);
	if (gpio_pin_get_raw(gpio, CORNE_BOOT_PIN) == 0) {
		rom_reset_usb_boot(0, 0);
	}

	return 0;
}

/* Run after GPIO setup (40) and before direct key scanning (90). */
SYS_INIT(corne_bootmagic_init, POST_KERNEL, 50);
