/* SPDX-License-Identifier: MIT */
#define DT_DRV_COMPAT ilia_qmk_mouse

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include "qmk_mouse.h"

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)
static struct qm_state state;
static const struct device *mouse_device;
K_MUTEX_DEFINE(mouse_lock);

static void emit(struct qm_report report, uint8_t changed_buttons) {
    /* One synchronized input frame keeps diagonal axes in one HID report. */
    input_report_rel(mouse_device, INPUT_REL_X, report.x, false, K_NO_WAIT);
    input_report_rel(mouse_device, INPUT_REL_Y, report.y, false, K_NO_WAIT);
    input_report_rel(mouse_device, INPUT_REL_HWHEEL, report.h, false, K_NO_WAIT);
    input_report_rel(mouse_device, INPUT_REL_WHEEL, report.v, !changed_buttons, K_NO_WAIT);

    /* ZMK counts button presses and releases. Emit one event per transition. */
    if (changed_buttons & 1) {
        input_report_key(mouse_device, INPUT_BTN_0, report.buttons & 1, !(changed_buttons & 2),
                         K_NO_WAIT);
    }
    if (changed_buttons & 2) {
        input_report_key(mouse_device, INPUT_BTN_1, !!(report.buttons & 2), true, K_NO_WAIT);
    }
}

static bool active(void) {
    return state.move.x || state.move.y || state.wheel.x || state.wheel.y;
}

static void tick(struct k_work *work);
K_WORK_DELAYABLE_DEFINE(mouse_work, tick);

static void tick(struct k_work *work) {
    k_mutex_lock(&mouse_lock, K_FOREVER);
    struct qm_report report = qm_tick(&state, (uint16_t)k_uptime_get());
    if (report.x || report.y || report.h || report.v) emit(report, 0);
    if (active()) k_work_schedule(&mouse_work, K_MSEC(1));
    k_mutex_unlock(&mouse_lock);
}

static int change(struct zmk_behavior_binding *binding, bool pressed) {
    if (binding->param1 >= 10) return -EINVAL;
    k_mutex_lock(&mouse_lock, K_FOREVER);
    uint8_t previous_buttons = state.buttons;
    struct qm_report report = qm_key(&state, binding->param1, pressed, (uint16_t)k_uptime_get());
    emit(report, previous_buttons ^ report.buttons);
    if (active()) k_work_schedule(&mouse_work, K_MSEC(1));
    else k_work_cancel_delayable(&mouse_work);
    k_mutex_unlock(&mouse_lock);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int press(struct zmk_behavior_binding *binding,
                 struct zmk_behavior_binding_event event) {
    return change(binding, true);
}

static int release(struct zmk_behavior_binding *binding,
                   struct zmk_behavior_binding_event event) {
    return change(binding, false);
}

static int init(const struct device *device) {
    mouse_device = device;
    return 0;
}

static const struct behavior_driver_api api = {
    .binding_pressed = press,
    .binding_released = release,
};

BEHAVIOR_DT_INST_DEFINE(0, init, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &api);
#endif
