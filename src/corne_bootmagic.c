#include <pico/bootrom.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>

/* Keebart's QMK bootmagic positions: Q = GP20, P = GP9. */
#if defined(CONFIG_SHIELD_CORNE_CHOC_PRO_WIRED_LEFT)
#define BOOTMAGIC_PIN 20
#elif defined(CONFIG_SHIELD_CORNE_CHOC_PRO_WIRED_RIGHT)
#define BOOTMAGIC_PIN 9
#endif

#ifdef BOOTMAGIC_PIN
static int corne_bootmagic_init(void) {
    const struct device *gpio = DEVICE_DT_GET(DT_NODELABEL(gpio0));

    if (!device_is_ready(gpio) || gpio_pin_configure(gpio, BOOTMAGIC_PIN, GPIO_INPUT | GPIO_PULL_UP)) {
        return 0;
    }

    k_busy_wait(10000);
    if (gpio_pin_get_raw(gpio, BOOTMAGIC_PIN) == 0) {
        rom_reset_usb_boot(0, 0);
    }

    return 0;
}

SYS_INIT(corne_bootmagic_init, APPLICATION, 1);
#endif
