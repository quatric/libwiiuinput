/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "libinput_wheel_proto.h"

#include <string.h>

int wheel_decode(const uint8_t *data, size_t bytes, wheel_report *out)
{
    if (bytes < WHEEL_REPORT_BYTES) return 0;

    /* 10 bits of wheel, 2 vendor bits, 11 buttons, 1 vendor bit, then the
     * two pedals, which rest at 0xFF. */
    uint32_t v = data[0] | (uint32_t)data[1] << 8 | (uint32_t)data[2] << 16;
    out->position = v & 0x3FF;
    out->buttons = (v >> 12) & 0x7FF;
    out->flags = (uint8_t)(((v >> 10) & 3) | ((v >> 23) & 1) << 2);
    out->accelerator = (uint8_t)(0xFF - data[3]);
    out->brake = (uint8_t)(0xFF - data[4]);
    return 1;
}

void wheel_cmd_init(uint8_t cmd[WHEEL_FEATURE_BYTES])
{
    memset(cmd, 0, WHEEL_FEATURE_BYTES);
    cmd[0] = 0xAF;
    cmd[1] = 0x01; /* hopping sequence */
}

void wheel_cmd_address(uint8_t cmd[WHEEL_FEATURE_BYTES], uint8_t a, uint8_t b)
{
    memset(cmd, 0, WHEEL_FEATURE_BYTES);
    cmd[0] = 0xB2;
    cmd[1] = a;
    cmd[2] = b;
}

void wheel_ff_constant(uint8_t out[WHEEL_OUTPUT_BYTES], int force)
{
    if (force > 127) force = 127;
    if (force < -127) force = -127;
    memset(out, 0, WHEEL_OUTPUT_BYTES);
    if (!force) {
        out[0] = 0x13; /* slot 1 off */
        return;
    }
    out[0] = 0x11;
    out[1] = 0x08;
    out[2] = (uint8_t)(0x80 + force);
    out[3] = 0x80;
}

int wheel_ff_autocenter(uint8_t out[2][WHEEL_OUTPUT_BYTES], uint16_t strength)
{
    uint32_t a, b;

    memset(out, 0, 2 * WHEEL_OUTPUT_BYTES);
    if (!strength) {
        out[0][0] = 0xF5;
        return 1;
    }
    if (strength <= 0xAAAA) {
        a = 0x0Cu * strength;
        b = 0x80u * strength;
    } else {
        a = 0x0Cu * 0xAAAA + 0x06u * (strength - 0xAAAA);
        b = 0x80u * 0xAAAA + 0xFFu * (strength - 0xAAAA);
    }
    a >>= 1;
    out[0][0] = 0xFE;
    out[0][1] = 0x0D;
    out[0][2] = out[0][3] = (uint8_t)(a / 0xAAAA);
    out[0][4] = (uint8_t)(b / 0xAAAA);
    out[1][0] = 0x14;
    return 2;
}
