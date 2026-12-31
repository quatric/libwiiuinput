/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The Logitech Speed Force Wireless wheel's bytes: the Wii racing wheel whose
 * USB receiver is 046d:c29c.  No libogc, so the host tests build it too.
 *
 * The setup commands and force feedback are the ones Linux sends (drivers/hid
 * hid-lg.c and hid-lg4ff.c); the report layout comes from the receiver's HID
 * descriptor (wiibrew.org/wiki/Logitech_USB_steering_wheel). */
#ifndef LIBINPUT_WHEEL_PROTO_H
#define LIBINPUT_WHEEL_PROTO_H

#include <stddef.h>
#include <stdint.h>

#define WHEEL_VID           0x046Du
#define WHEEL_PID           0xC29Cu
#define WHEEL_REPORT_BYTES  5u /* input */
#define WHEEL_FEATURE_BYTES 8u /* setup commands */
#define WHEEL_OUTPUT_BYTES  7u /* force feedback */
#define WHEEL_LINK_WAIT_MS  40 /* between the two setup commands */

typedef struct {
    uint16_t position;          /* 0 full left .. 1023 full right */
    uint16_t buttons;           /* the 11 button bits */
    uint8_t flags;              /* the 3 vendor bits, meaning unknown */
    uint8_t accelerator, brake; /* 0 released .. 255 floored */
} wheel_report;

/* 1 and `out` filled when `bytes` holds a whole report. */
int wheel_decode(const uint8_t *data, size_t bytes, wheel_report *out);

/* The two feature reports that link the receiver to the wheel. */
void wheel_cmd_init(uint8_t cmd[WHEEL_FEATURE_BYTES]);
void wheel_cmd_address(uint8_t cmd[WHEEL_FEATURE_BYTES], uint8_t a, uint8_t b);

/* Constant force in slot 1: -127..127, 0 stops it. */
void wheel_ff_constant(uint8_t out[WHEEL_OUTPUT_BYTES], int force);
/* Centring spring, strength 0..0xFFFF: writes one report (off) or two
 * (set, then switch on) and returns how many. */
int wheel_ff_autocenter(uint8_t out[2][WHEEL_OUTPUT_BYTES], uint16_t strength);

#endif
