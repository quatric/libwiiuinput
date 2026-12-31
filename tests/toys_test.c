/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Host test of the figure readers' messages: `make test`. */
#include <stdio.h>
#include <string.h>

#include "libinput_toys_proto.h"

static int failures;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            printf("toys_test.c:%d: %s\n", __LINE__, #x);                                                              \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

int main(void)
{
    uint8_t out[TOY_PACKET], in[TOY_PACKET] = {'S', 0x01, 0x0C, 0x00, 0x80}, data[16];
    uint16_t slots;
    int slot, block;

    portal_command(out, 'A', (const uint8_t *)"\x01", 1);
    CHECK(out[0] == 'A' && out[1] == 1 && !out[2]);
    CHECK(portal_status(in, sizeof(in), &slots) && slots == 0x0021);
    CHECK(!portal_block(in, sizeof(in), &slot, &block, data));
    memset(in, 0x5A, sizeof(in));
    memcpy(in, "Q\x12\x01", 3);
    CHECK(portal_block(in, sizeof(in), &slot, &block, data) && slot == 2 && block == 1 && data[15] == 0x5A);
    in[1] = 0x01; /* nothing in that slot */
    CHECK(!portal_block(in, sizeof(in), &slot, &block, data));

    base_command(out, 0x80, 0, (const uint8_t *)"(c) Disney 2013", 15);
    CHECK(!memcmp(out, "\xFF\x11\x80\x00(c) Disney 2013\xB6", 20));

    input_base_figure f[INPUT_BASE_FIGURES];
    memset(in, 0, sizeof(in));
    memcpy(in, "\xAA\x05\x07\x10\x09\x21\x09", 7);
    for (int i = 0; i < 7; i++)
        in[7] += in[i];
    CHECK(base_figures(in, sizeof(in), 7, f) == 2);
    CHECK(f[0].position == 1 && !f[0].order && f[1].position == 2 && f[1].order == 1);
    CHECK(base_figures(in, sizeof(in), 8, f) == -1);
    in[7]++;
    CHECK(base_figures(in, sizeof(in), 7, f) == -1);
    in[1] = 0xFF; /* a length past the end */
    CHECK(base_figures(in, sizeof(in), 7, f) == -1);

    memset(in, 0, sizeof(in));
    memcpy(in, "\xAB\x04\x02\x09\x00\x00\xBA", 7);
    CHECK(base_changed(in, sizeof(in)));

    printf("toys_test: %s\n", failures ? "FAILED" : "ok");
    return failures != 0;
}
