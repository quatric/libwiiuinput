/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Host test of the Wii wheel's bytes: `make test`.  It checks the code against
 * the receiver's HID descriptor and Linux's commands, not against a wheel. */
#include <stdio.h>
#include <string.h>

#include "libinput_wheel_proto.h"

static int failures;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            printf("wheel_test.c:%d: %s\n", __LINE__, #x);                                                             \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static int same(const uint8_t *a, const char *b, size_t n)
{
    return !memcmp(a, b, n);
}

int main(void)
{
    wheel_report r;
    uint8_t in[5] = {0x00, 0x02, 0x00, 0xFF, 0xFF};

    CHECK(wheel_decode(in, 5, &r));
    CHECK(r.position == 512 && !r.buttons && !r.flags && !r.accelerator && !r.brake);
    CHECK(!wheel_decode(in, 4, &r));
    /* full right, first button, accelerator floored */
    memcpy(in, "\xFF\x13\x00\x00\xFF", 5);
    CHECK(wheel_decode(in, 5, &r));
    CHECK(r.position == 1023 && r.buttons == 1 && !r.flags && r.accelerator == 255 && !r.brake);
    /* last button and every vendor bit */
    memcpy(in, "\x00\x0C\xC0\xFF\x00", 5);
    CHECK(wheel_decode(in, 5, &r));
    CHECK(!r.position && r.buttons == 0x400 && r.flags == 7 && !r.accelerator && r.brake == 255);

    uint8_t cmd[WHEEL_FEATURE_BYTES];
    wheel_cmd_init(cmd);
    CHECK(same(cmd, "\xAF\x01\0\0\0\0\0\0", 8));
    wheel_cmd_address(cmd, 0x12, 0x34);
    CHECK(same(cmd, "\xB2\x12\x34\0\0\0\0\0", 8));

    uint8_t f[WHEEL_OUTPUT_BYTES];
    wheel_ff_constant(f, 0);
    CHECK(same(f, "\x13\0\0\0\0\0\0", 7));
    wheel_ff_constant(f, 500);
    CHECK(same(f, "\x11\x08\xFF\x80\0\0\0", 7));
    wheel_ff_constant(f, -500);
    CHECK(same(f, "\x11\x08\x01\x80\0\0\0", 7));

    uint8_t a[2][WHEEL_OUTPUT_BYTES];
    CHECK(wheel_ff_autocenter(a, 0) == 1);
    CHECK(same(a[0], "\xF5\0\0\0\0\0\0", 7));
    CHECK(wheel_ff_autocenter(a, 0xFFFF) == 2);
    CHECK(same(a[0], "\xFE\x0D\x07\x07\xFF\0\0", 7));
    CHECK(same(a[1], "\x14\0\0\0\0\0\0", 7));

    printf("wheel_test: %s\n", failures ? "FAILED" : "ok");
    return failures != 0;
}
