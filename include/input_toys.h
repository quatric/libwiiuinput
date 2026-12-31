/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The USB figure readers (HAVE_TOYS): the Skylanders Portal of Power
 * (1430:0150) and the Disney Infinity Base (0e6f:0129).  INPUT_Update() finds
 * and reads them.  Nothing is written to a figure.  Written from the Dolphin
 * emulator's versions of them and untested on real hardware. */
#ifndef INPUT_TOYS_H
#define INPUT_TOYS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

bool INPUT_PortalConnected(void);
/* A bit for each of the portal's 16 figure slots that holds a figure. */
uint16_t INPUT_PortalFigures(void);
void INPUT_PortalColor(uint8_t r, uint8_t g, uint8_t b);
/* Asks for one 16-byte block of the figure in `slot`.  False while an earlier
 * one is waiting to be sent. */
bool INPUT_PortalReadBlock(int slot, int block);
/* The block that last arrived, once. */
bool INPUT_PortalBlock(int *slot, int *block, uint8_t data[16]);

typedef struct {
    uint8_t position; /* 1 the hexagon, 2 player one, 3 player two */
    uint8_t order;    /* the order it was put on, 0-15 */
} input_base_figure;

#define INPUT_BASE_FIGURES 9

bool INPUT_BaseConnected(void);
/* How many figures and discs are on the base, the first `max` in `out`. */
int INPUT_BaseFigures(input_base_figure *out, int max);
/* Lights a part of the base: 1 the hexagon, 2 player one, 3 player two. */
void INPUT_BaseColor(int position, uint8_t r, uint8_t g, uint8_t b);

/* Where their steps and errors go, e.g. INPUT_ToysSetLog(printf). */
void INPUT_ToysSetLog(int (*print)(const char *fmt, ...));

#ifdef __cplusplus
}
#endif

#endif
