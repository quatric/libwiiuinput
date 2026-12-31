/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "libinput_ext_proto.h"

#include <string.h>

typedef struct {
    uint16_t raw, button;
} bit;

#define COUNT(a) (sizeof(a) / sizeof(a[0]))

static uint16_t pick(uint32_t pressed, const bit *map, size_t n)
{
    uint16_t buttons = 0;

    for (size_t i = 0; i < n; i++)
        if (pressed & map[i].raw) buttons |= map[i].button;
    return buttons;
}

input_ext_type ext_identify(const uint8_t id[6])
{
    static const struct {
        uint8_t id[6];
        input_ext_type type;
    } known[] = {
        {{0xff, 0x00, 0xa4, 0x20, 0x00, 0x13}, INPUT_EXT_DRAWSOME},
        {{0x00, 0x00, 0xa4, 0x20, 0x01, 0x03}, INPUT_EXT_GUITAR},
        {{0x01, 0x00, 0xa4, 0x20, 0x01, 0x03}, INPUT_EXT_DRUMS},
        {{0x03, 0x00, 0xa4, 0x20, 0x01, 0x03}, INPUT_EXT_TURNTABLE},
        {{0x00, 0x00, 0xa4, 0x20, 0x01, 0x11}, INPUT_EXT_TAIKO},
        {{0x00, 0x00, 0xa4, 0x20, 0x01, 0x10}, INPUT_EXT_SHINKANSEN},
    };

    for (size_t i = 0; i < COUNT(known); i++)
        if (!memcmp(id, known[i].id, 6)) return known[i].type;
    return INPUT_EXT_NONE;
}

/* Buttons read 0 while held. */
void ext_decode(input_ext_type type, const uint8_t *b, size_t n, input_extension *out)
{
    memset(out, 0, sizeof(*out));
    out->type = type;
    if (n < 6) return;

    uint32_t word = ~(uint32_t)(b[4] | b[5] << 8) & 0xFFFF; /* guitar and turntable */

    if (type == INPUT_EXT_GUITAR || type == INPUT_EXT_DRUMS || type == INPUT_EXT_TURNTABLE) {
        out->stick_x = (int8_t)((b[0] & 0x3F) - 32);
        out->stick_y = (int8_t)((b[1] & 0x3F) - 32);
    }

    switch (type) {
    case INPUT_EXT_DRAWSOME:
        out->pen_x = (uint16_t)(b[0] | b[1] << 8);
        out->pen_y = (uint16_t)(b[2] | b[3] << 8);
        out->pressure = (uint16_t)(b[4] | (b[5] & 0x07) << 8);
        out->pen_down = !(b[5] & 0x80);
        break;
    case INPUT_EXT_GUITAR: {
        static const bit map[] = {
            {0x0004, INPUT_EXT_PLUS},          {0x0010, INPUT_EXT_MINUS},    {0x0100, INPUT_GUITAR_STRUM_UP},
            {0x0040, INPUT_GUITAR_STRUM_DOWN}, {0x1000, INPUT_GUITAR_GREEN}, {0x4000, INPUT_GUITAR_RED},
            {0x0800, INPUT_GUITAR_YELLOW},     {0x2000, INPUT_GUITAR_BLUE},  {0x8000, INPUT_GUITAR_ORANGE}};
        out->buttons = pick(word, map, COUNT(map));
        out->touch_bar = b[2] & 0x1F;
        out->whammy = b[3] & 0x1F;
        break;
    }
    case INPUT_EXT_DRUMS: {
        static const bit keys[] = {{0x04, INPUT_EXT_PLUS}, {0x10, INPUT_EXT_MINUS}};
        static const bit pads[] = {{0x04, INPUT_DRUM_BASS},   {0x08, INPUT_DRUM_BLUE}, {0x10, INPUT_DRUM_GREEN},
                                   {0x20, INPUT_DRUM_YELLOW}, {0x40, INPUT_DRUM_RED},  {0x80, INPUT_DRUM_ORANGE}};
        static const bit ids[] = {{0x5B, INPUT_DRUM_BASS}, {0x59, INPUT_DRUM_RED},    {0x51, INPUT_DRUM_YELLOW},
                                  {0x4F, INPUT_DRUM_BLUE}, {0x4E, INPUT_DRUM_ORANGE}, {0x52, INPUT_DRUM_GREEN}};
        out->buttons = (uint16_t)(pick((uint8_t)~b[4], keys, COUNT(keys)) | pick((uint8_t)~b[5], pads, COUNT(pads)));
        if (!(b[3] & 0x02)) { /* velocity present */
            uint8_t softness =
                (uint8_t)((b[4] & 1) | (b[4] >> 7) << 1 | (b[3] & 1) << 2 | (b[2] & 1) << 3 | (b[3] >> 5) << 4);
            for (size_t i = 0; i < COUNT(ids); i++)
                if ((b[2] >> 1) == ids[i].raw) {
                    out->hit_pad = ids[i].button;
                    out->hit_velocity = (uint8_t)(127 - softness);
                }
        }
        break;
    }
    case INPUT_EXT_TURNTABLE: {
        static const bit map[] = {
            {0x0004, INPUT_EXT_PLUS},     {0x0010, INPUT_EXT_MINUS},     {0x0800, INPUT_DJ_LEFT_GREEN},
            {0x0020, INPUT_DJ_LEFT_RED},  {0x8000, INPUT_DJ_LEFT_BLUE},  {0x2000, INPUT_DJ_RIGHT_GREEN},
            {0x0002, INPUT_DJ_RIGHT_RED}, {0x0400, INPUT_DJ_RIGHT_BLUE}, {0x1000, INPUT_DJ_EUPHORIA}};
        int left = (b[3] & 0x1F) | (b[4] & 1) << 5;
        int right = (b[2] >> 7) | (b[1] >> 6) << 1 | (b[0] >> 6) << 3 | (b[2] & 1) << 5;
        out->buttons = pick(word, map, COUNT(map));
        out->left_table = (int8_t)(left >= 32 ? left - 64 : left);
        out->right_table = (int8_t)(right >= 32 ? right - 64 : right);
        out->crossfade = (b[2] >> 1) & 0x0F;
        out->effect_dial = (uint8_t)((b[3] >> 5) | ((b[2] >> 5) & 3) << 3);
        break;
    }
    case INPUT_EXT_TAIKO: {
        static const bit map[] = {{0x40, INPUT_TAIKO_LEFT_CENTER},
                                  {0x10, INPUT_TAIKO_RIGHT_CENTER},
                                  {0x20, INPUT_TAIKO_LEFT_RIM},
                                  {0x08, INPUT_TAIKO_RIGHT_RIM}};
        out->buttons = pick((uint8_t)~b[5], map, COUNT(map));
        break;
    }
    case INPUT_EXT_SHINKANSEN: {
        /* the buttons are bytes 6 and 7: only the longer reports have them */
        static const bit map[] = {{0x0100, INPUT_TRAIN_UP},    {0x0040, INPUT_TRAIN_DOWN}, {0x0200, INPUT_TRAIN_LEFT},
                                  {0x0080, INPUT_TRAIN_RIGHT}, {0x2000, INPUT_TRAIN_A},    {0x4000, INPUT_TRAIN_B},
                                  {0x1000, INPUT_TRAIN_C},     {0x0800, INPUT_TRAIN_D},    {0x0010, INPUT_TRAIN_SELECT},
                                  {0x0004, INPUT_TRAIN_START}};
        out->brake = b[2];
        out->power = b[3];
        if (n >= 8) out->buttons = pick(~(uint32_t)(b[6] | b[7] << 8) & 0xFFFF, map, COUNT(map));
        break;
    }
    default:
        break;
    }
}
