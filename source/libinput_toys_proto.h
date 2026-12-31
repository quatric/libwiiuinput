/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The figure readers' messages.  No libogc, so the host tests build it too. */
#ifndef LIBINPUT_TOYS_PROTO_H
#define LIBINPUT_TOYS_PROTO_H

#include <stddef.h>
#include <stdint.h>

#include "input_toys.h"

#define TOY_PACKET 32u

/* Portal: commands are a letter and its arguments, padded to 32 bytes. */
void portal_command(uint8_t out[TOY_PACKET], char letter, const uint8_t *args, size_t count);
/* 1 and the occupied slots from an 'S' report. */
int portal_status(const uint8_t *in, size_t bytes, uint16_t *slots);
/* 1 from a 'Q' report that carries a figure's block. */
int portal_block(const uint8_t *in, size_t bytes, int *slot, int *block, uint8_t data[16]);

/* Base: FF, length, command, sequence, data, sum. */
void base_command(uint8_t out[TOY_PACKET], uint8_t command, uint8_t sequence, const uint8_t *data, size_t count);
/* The reply to "which figures": the number in `out`, or -1 when `in` is not
 * the reply to `sequence`. */
int base_figures(const uint8_t *in, size_t bytes, uint8_t sequence, input_base_figure out[INPUT_BASE_FIGURES]);
/* 1 for the report the base sends by itself when a figure comes or goes. */
int base_changed(const uint8_t *in, size_t bytes);

#endif
