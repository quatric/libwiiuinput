#ifndef LIBINPUT_INTERNAL_H
#define LIBINPUT_INTERNAL_H

#include "input_wiiu.h"

extern int inpw_screen_w, inpw_screen_h;

void inpw_set_source(const char *name);
/* Milliseconds since boot, free running. */
uint32_t inpw_now_ms(void);

int32_t inpw_pads_init(uint32_t flags);
void inpw_pads_shutdown(void);
void inpw_pads_update(void);

int32_t inpw_keyboard_init(void);
void inpw_keyboard_shutdown(void);
void inpw_keyboard_update(void);

/* The one HID client: mice, the GameCube adapter, USB pads and the devices of
 * libinput_extras.c. */
int32_t inpw_hid_init(bool mouse, bool gcadapter, bool hidpads, bool extras);
void inpw_hid_shutdown(void);
/* Rumble and polls that go out from the main thread. */
void inpw_hid_update(void);

/* The adapter's ports as of now, once a frame before they are read. */
void inpw_gcadapter_update(void);

/* Mouse motion gathered by the HID client since the last call. */
void inpw_hid_mouse_take(int *dx, int *dy, int *wheel, uint8_t *held, uint8_t *pressed, bool *connected);

void inpw_mouse_update(void);
void inpw_mouse_set_bounds(int w, int h);
void inpw_cursor_update(void);

/* The wheel and the figure readers (libinput_extras.c) over that client. */
enum { EXTRA_WHEEL, EXTRA_PORTAL, EXTRA_BASE, EXTRA_COUNT };
#define HID_REPORT_INPUT   1
#define HID_REPORT_OUTPUT  2
#define HID_REPORT_FEATURE 3
void inpw_hid_lock(void);
void inpw_hid_unlock(void);
/* Whether the device is plugged in; `gen` changes with each plugging and
 * `idle` says a write can be made. */
bool inpw_hid_extra_get(int which, uint32_t *gen, bool *idle);
/* `type` 0 is the interrupt OUT pipe (SET_REPORT where there is none), else a
 * report type for SET_REPORT. */
bool inpw_hid_extra_write(int which, int type, const uint8_t *data, uint32_t bytes);
void inpw_extra_init(bool wheel, bool toys);
int inpw_extra_match(uint16_t vid, uint16_t pid);
void inpw_extra_report(int which, const uint8_t *data, uint32_t bytes); /* HID thread, locked */
void inpw_extra_update(void);
/* The reports to send as the device is let go. */
int inpw_extra_farewell(int which, uint8_t out[2][7]);

/* Pen tablets (libinput_tablet.c) and the uDraw (libinput_udraw.c). */
bool inpw_tablet_vendor(uint16_t vid);
bool inpw_tablet_running(void);
void inpw_udraw_update(void);
bool inpw_udraw_on(int chan);
/* One of input_ext.h's accessories is on it. */
bool inpw_extension_on(int chan);
void inpw_udraw_debug(int chan, uint8_t *ext, uint8_t id[6], bool *id_read);
/* A Classic Controller read from its registers: WPAD_CLASSIC_BUTTON_* bits. */
bool inpw_extreg_classic(int chan, uint32_t *buttons, float st[4], float tr[2]);
#ifdef HAVE_TABLET
#include "input_tablet.h"
bool inpw_udraw_pop(tb_sample *out);
bool inpw_udraw_state(tb_sample *out);
bool inpw_udraw_info(tb_info *info);
void inpw_udraw_extent(int32_t *w, int32_t *h);
#endif

#endif
