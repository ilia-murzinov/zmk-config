/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* Independent implementation of QMK's default accelerated mouse-key rules.
 * Settings come from the saved Vial export, not ZMK speed units.
 * Reference: vial-kb/vial-qmk, quantum/mousekey.c (default mode).
 */
struct qm_channel {
    int8_t x, y;
    uint8_t repeat;
    uint16_t last;
};

struct qm_state {
    struct qm_channel move, wheel;
    uint8_t buttons;
};

struct qm_report {
    int8_t x, y, h, v;
    uint8_t buttons;
};

struct qm_config {
    uint16_t delay, interval, delta, max_speed, ramp;
};

#include "vial_mouse_settings.h"

static inline int8_t qm_step(const struct qm_config *config, uint8_t repeat) {
    unsigned value = repeat == 0 ? config->delta :
        repeat >= config->ramp ? config->delta * config->max_speed :
        config->delta * config->max_speed * repeat / config->ramp;
    return value > 127 ? 127 : value == 0 ? 1 : value;
}

static inline int8_t qm_diagonal(int value) {
    int scaled = value * 181;
    return (scaled + (scaled < 0 ? -128 : 128)) / 256;
}

static inline struct qm_report qm_send(struct qm_state *state, uint16_t now,
                                      int x, int y, int h, int v) {
    if (x || y) state->move.last = now;
    if (h || v) state->wheel.last = now;
    return (struct qm_report){x, y, h, v, state->buttons};
}

/* Codes: left/right/up/down, wheel left/right/up/down, button 1/2.
 * Opposite directions use QMK's last-pressed rule. Releasing the winner
 * clears that axis; it does not resume a previously held opposite key.
 */
static inline struct qm_report qm_key(struct qm_state *state, unsigned code,
                                     bool pressed, uint16_t now) {
    if (code < 8) {
        struct qm_channel *channel = code < 4 ? &state->move : &state->wheel;
        const struct qm_config *config = code < 4 ? &qm_move_config : &qm_wheel_config;
        int8_t *axis = code % 4 < 2 ? &channel->x : &channel->y;
        int sign = (code == 0 || code == 2 || code == 4 || code == 7) ? -1 : 1;
        if (pressed) *axis = sign * qm_step(config, channel->repeat);
        else if ((*axis > 0) == (sign > 0)) *axis = 0;
    } else if (code < 10) {
        uint8_t mask = 1u << (code - 8);
        if (pressed) state->buttons |= mask;
        else state->buttons &= ~mask;
    }
    if (!state->move.x && !state->move.y) state->move.repeat = 0;
    if (!state->wheel.x && !state->wheel.y) state->wheel.repeat = 0;
    return qm_send(state, now, state->move.x, state->move.y,
                   state->wheel.x, state->wheel.y);
}

static inline bool qm_tick_channel(struct qm_channel *channel,
                                  const struct qm_config *config, uint16_t now,
                                  int8_t *x, int8_t *y) {
    if (!(channel->x || channel->y) ||
        (uint16_t)(now - channel->last) <=
            (channel->repeat ? config->interval : config->delay)) return false;
    if (channel->repeat < 255) channel->repeat++;
    int unit = qm_step(config, channel->repeat);
    *x = channel->x == 0 ? 0 : channel->x < 0 ? -unit : unit;
    *y = channel->y == 0 ? 0 : channel->y < 0 ? -unit : unit;
    if (*x && *y) {
        *x = qm_diagonal(*x);
        *y = qm_diagonal(*y);
    }
    return true;
}

static inline struct qm_report qm_tick(struct qm_state *state, uint16_t now) {
    int8_t x = 0, y = 0, h = 0, v = 0;
    qm_tick_channel(&state->move, &qm_move_config, now, &x, &y);
    qm_tick_channel(&state->wheel, &qm_wheel_config, now, &h, &v);
    return qm_send(state, now, x, y, h, v);
}
