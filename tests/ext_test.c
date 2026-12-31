/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Host test of the accessory decoders: `make test`.  The reports are built
 * the way Dolphin's emulated accessories build them. */
#include <stdio.h>
#include <string.h>

#include "libinput_ext_proto.h"

static int failures;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            printf("ext_test.c:%d: %s\n", __LINE__, #x);                                                               \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static input_extension decode(input_ext_type type, const char *bytes, size_t n)
{
    input_extension e;

    ext_decode(type, (const uint8_t *)bytes, n, &e);
    return e;
}

int main(void)
{
    input_extension e;

    CHECK(ext_identify((const uint8_t *)"\xFF\x00\xA4\x20\x00\x13") == INPUT_EXT_DRAWSOME);
    CHECK(ext_identify((const uint8_t *)"\x01\x00\xA4\x20\x01\x03") == INPUT_EXT_DRUMS);
    CHECK(ext_identify((const uint8_t *)"\x00\x00\xA4\x20\x01\x01") == INPUT_EXT_NONE);

    e = decode(INPUT_EXT_DRAWSOME, "\x34\x12\x78\x06\xFF\x47", 6);
    CHECK(e.pen_x == 0x1234 && e.pen_y == 0x0678 && e.pressure == 0x7FF && e.pen_down);
    e = decode(INPUT_EXT_DRAWSOME, "\0\0\0\0\0\xC0", 6);
    CHECK(!e.pen_down && !e.pressure);

    /* idle guitar, then green + strum down */
    e = decode(INPUT_EXT_GUITAR, "\x20\x20\x0F\x00\xFF\xFF", 6);
    CHECK(!e.buttons && !e.stick_x && !e.stick_y && e.touch_bar == 15 && !e.whammy);
    e = decode(INPUT_EXT_GUITAR, "\x3F\x00\x0F\x1F\xBF\xEF", 6);
    CHECK(e.buttons == (INPUT_GUITAR_GREEN | INPUT_GUITAR_STRUM_DOWN));
    CHECK(e.stick_x == 31 && e.stick_y == -32 && e.whammy == 31);

    /* idle drums, then the red pad at full strength */
    e = decode(INPUT_EXT_DRUMS, "\xE0\xE0\xFF\xFF\xFF\xFF", 6);
    CHECK(!e.buttons && !e.hit_pad);
    e = decode(INPUT_EXT_DRUMS, "\xE0\xE0\xB2\x0C\x7E\xBF", 6);
    CHECK(e.buttons == INPUT_DRUM_RED && e.hit_pad == INPUT_DRUM_RED && e.hit_velocity == 127);

    /* turntable at rest, then left table -1, right table +31, right red */
    e = decode(INPUT_EXT_TURNTABLE, "\x20\x20\x10\x00\xFE\xFF", 6);
    CHECK(!e.buttons && !e.left_table && !e.right_table && e.crossfade == 8);
    e = decode(INPUT_EXT_TURNTABLE, "\xE0\xE0\x80\x1F\xFD\xFF", 6);
    CHECK(e.left_table == -1 && e.right_table == 31 && e.buttons == INPUT_DJ_RIGHT_RED);

    e = decode(INPUT_EXT_TAIKO, "\0\0\0\0\0\xB7", 6);
    CHECK(e.buttons == (INPUT_TAIKO_LEFT_CENTER | INPUT_TAIKO_RIGHT_RIM));

    e = decode(INPUT_EXT_SHINKANSEN, "\0\0\x35\xFF\0\0\xFF\xDF", 8);
    CHECK(e.brake == 0x35 && e.power == 0xFF && e.buttons == INPUT_TRAIN_A);
    e = decode(INPUT_EXT_SHINKANSEN, "\0\0\x35\xFF\0\0", 6);
    CHECK(e.brake == 0x35 && !e.buttons);

    printf("ext_test: %s\n", failures ? "FAILED" : "ok");
    return failures != 0;
}
