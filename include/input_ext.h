/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Included by input_wii.h. */
#ifndef INPUT_EXT_H
#define INPUT_EXT_H

#include <stdbool.h>
#include <stdint.h>

/* ---- Other Wii Remote accessories (HAVE_EXTENSIONS) ----
 *
 * Extensions libogc does not know, or takes for another. Apps link with
 * -Wl,--wrap=classic_ctrl_handshake,--wrap=guitar_hero_3_handshake,--wrap=parse_event
 * The layouts are the ones the Dolphin emulator gives these accessories;
 * none has been tried on real hardware. */
typedef enum {
    INPUT_EXT_NONE = 0, /* nothing, or an extension not listed here */
    INPUT_EXT_DRAWSOME, /* Ubisoft's Drawsome tablet */
    INPUT_EXT_GUITAR,
    INPUT_EXT_DRUMS,
    INPUT_EXT_TURNTABLE,
    INPUT_EXT_TAIKO,     /* TaTaCon, the Taiko no Tatsujin drum */
    INPUT_EXT_SHINKANSEN /* the Densha de GO! Shinkansen controller */
} input_ext_type;

/* input_extension.buttons, by type */
#define INPUT_EXT_PLUS           0x0001u /* guitar, drums, turntable */
#define INPUT_EXT_MINUS          0x0002u
#define INPUT_GUITAR_STRUM_UP    0x0004u
#define INPUT_GUITAR_STRUM_DOWN  0x0008u
#define INPUT_GUITAR_GREEN       0x0010u
#define INPUT_GUITAR_RED         0x0020u
#define INPUT_GUITAR_YELLOW      0x0040u
#define INPUT_GUITAR_BLUE        0x0080u
#define INPUT_GUITAR_ORANGE      0x0100u
#define INPUT_DRUM_GREEN         0x0010u
#define INPUT_DRUM_RED           0x0020u
#define INPUT_DRUM_YELLOW        0x0040u
#define INPUT_DRUM_BLUE          0x0080u
#define INPUT_DRUM_ORANGE        0x0100u
#define INPUT_DRUM_BASS          0x0200u
#define INPUT_DJ_LEFT_GREEN      0x0004u
#define INPUT_DJ_LEFT_RED        0x0008u
#define INPUT_DJ_LEFT_BLUE       0x0010u
#define INPUT_DJ_RIGHT_GREEN     0x0020u
#define INPUT_DJ_RIGHT_RED       0x0040u
#define INPUT_DJ_RIGHT_BLUE      0x0080u
#define INPUT_DJ_EUPHORIA        0x0100u
#define INPUT_TAIKO_LEFT_CENTER  0x0001u
#define INPUT_TAIKO_RIGHT_CENTER 0x0002u
#define INPUT_TAIKO_LEFT_RIM     0x0004u
#define INPUT_TAIKO_RIGHT_RIM    0x0008u
#define INPUT_TRAIN_UP           0x0001u
#define INPUT_TRAIN_DOWN         0x0002u
#define INPUT_TRAIN_LEFT         0x0004u
#define INPUT_TRAIN_RIGHT        0x0008u
#define INPUT_TRAIN_A            0x0010u
#define INPUT_TRAIN_B            0x0020u
#define INPUT_TRAIN_C            0x0040u
#define INPUT_TRAIN_D            0x0080u
#define INPUT_TRAIN_SELECT       0x0100u
#define INPUT_TRAIN_START        0x0200u

/* Fields a type does not have are 0. */
typedef struct {
    input_ext_type type;
    uint16_t buttons;
    int8_t stick_x, stick_y; /* guitar, drums, turntable: -32..31 */
    /* Drawsome: the game's range is x 0..0x27ff and y 0..0x16ff */
    uint16_t pen_x, pen_y, pressure; /* pressure 0..0x7ff */
    bool pen_down;
    uint8_t whammy, touch_bar;      /* guitar, 0..31; touch_bar 15 when untouched or absent */
    uint16_t hit_pad;               /* drums: the INPUT_DRUM_* a new velocity is for */
    uint8_t hit_velocity;           /* drums: 0..127, hardest at 127 */
    int8_t left_table, right_table; /* turntable, -32..31 */
    uint8_t crossfade, effect_dial; /* turntable: 0..15 and 0..31 */
    uint8_t brake, power;           /* Shinkansen: the raw bytes */
} input_extension;

#endif
