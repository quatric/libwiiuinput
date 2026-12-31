/* SPDX-License-Identifier: GPL-3.0-or-later */
/* From the Dolphin emulator's IOS/USB/Emulated (Skylander.cpp, Infinity.cpp). */
#include "libinput_toys_proto.h"

#include <string.h>

void portal_command(uint8_t out[TOY_PACKET], char letter, const uint8_t *args, size_t count)
{
    memset(out, 0, TOY_PACKET);
    out[0] = (uint8_t)letter;
    if (count && count < TOY_PACKET) memcpy(out + 1, args, count);
}

int portal_status(const uint8_t *in, size_t bytes, uint16_t *slots)
{
    if (bytes < 5 || in[0] != 'S') return 0;

    /* two bits a slot, the low one set while a figure is there */
    uint32_t v = in[1] | (uint32_t)in[2] << 8 | (uint32_t)in[3] << 16 | (uint32_t)in[4] << 24;
    *slots = 0;
    for (int i = 0; i < 16; i++)
        if (v >> (2 * i) & 1) *slots |= (uint16_t)(1u << i);
    return 1;
}

int portal_block(const uint8_t *in, size_t bytes, int *slot, int *block, uint8_t data[16])
{
    if (bytes < 19 || in[0] != 'Q' || (in[1] & 0xF0) != 0x10) return 0;
    *slot = in[1] & 0x0F;
    *block = in[2];
    memcpy(data, in + 3, 16);
    return 1;
}

static uint8_t sum(const uint8_t *p, size_t n)
{
    unsigned total = 0;

    while (n--)
        total += *p++;
    return (uint8_t)total;
}

void base_command(uint8_t out[TOY_PACKET], uint8_t command, uint8_t sequence, const uint8_t *data, size_t count)
{
    memset(out, 0, TOY_PACKET);
    if (count > TOY_PACKET - 5) count = TOY_PACKET - 5;
    out[0] = 0xFF;
    out[1] = (uint8_t)(count + 2);
    out[2] = command;
    out[3] = sequence;
    if (count) memcpy(out + 4, data, count);
    out[4 + count] = sum(out, 4 + count);
}

int base_figures(const uint8_t *in, size_t bytes, uint8_t sequence, input_base_figure out[INPUT_BASE_FIGURES])
{
    int n = 0;

    /* AA, length, sequence, two bytes a figure, sum */
    if (bytes < 4 || in[0] != 0xAA || in[2] != sequence || !(in[1] & 1)) return -1;
    size_t end = 2u + in[1];
    if (end >= bytes || sum(in, end) != in[end]) return -1;
    for (size_t i = 3; i + 1 < end && n < INPUT_BASE_FIGURES; i += 2) {
        out[n].position = in[i] >> 4;
        out[n].order = in[i] & 0x0F;
        n++;
    }
    return n;
}

int base_changed(const uint8_t *in, size_t bytes)
{
    return bytes >= 7 && in[0] == 0xAB && sum(in, 6) == in[6];
}
