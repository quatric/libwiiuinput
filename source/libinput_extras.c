/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The USB devices that are not controllers with a layout: the Logitech Speed
 * Force Wireless wheel's receiver, the Skylanders portal and the Disney
 * Infinity base.  libinput_hidclient.c holds the devices and calls in; the
 * bytes are in the _proto files, which are libwiiinput's. */
#if defined(HAVE_WHEEL) || defined(HAVE_TOYS)
#include <string.h>

#include <coreinit/time.h>

#include "libinput_internal.h"
#include "libinput_toys_proto.h"
#include "libinput_wheel_proto.h"

#define BASE_ASK_MS 500

static int (*wheel_log)(const char *fmt, ...);
static int (*toys_log)(const char *fmt, ...);
static bool want[EXTRA_COUNT];
static uint32_t gen[EXTRA_COUNT];
static bool here[EXTRA_COUNT];

/* Written by the HID thread's reports, under inpw_hid_lock(). */
static struct {
    wheel_report state;
    bool reporting;
} wr;
static struct {
    bool reporting, have_block;
    uint16_t slots;
    uint8_t data[16];
    int slot, block;
} pr;
static struct {
    bool reporting, ask_now;
    uint8_t asked;
    int count;
    input_base_figure figures[INPUT_BASE_FIGURES];
} br;

/* The main thread's: setup steps and what still has to be sent. */
static struct {
    int step; /* 0 init, 1 wait, 2 address, 3 running */
    uint32_t waited;
    int force;
    bool force_dirty;
    uint16_t spring;
    uint8_t spring_cmd[2][WHEEL_OUTPUT_BYTES];
    int spring_count, spring_next;
} w;
static struct {
    int setup; /* 0 reset, 1 switch on, 2 running */
    bool color_dirty, want_block;
    uint8_t color[3], ask[2];
} p;
static struct {
    bool active;
    uint8_t sequence;
    uint32_t asked_at;
    uint8_t color[3][3];
    bool color_dirty[3];
} b;

void inpw_extra_init(bool wheel, bool toys)
{
#ifndef HAVE_WHEEL
    wheel = false;
#endif
#ifndef HAVE_TOYS
    toys = false;
#endif
    want[EXTRA_WHEEL] = wheel;
    want[EXTRA_PORTAL] = want[EXTRA_BASE] = toys;
    memset(here, 0, sizeof(here));
    memset(&wr, 0, sizeof(wr));
    memset(&pr, 0, sizeof(pr));
    memset(&br, 0, sizeof(br));
    memset(&w, 0, sizeof(w));
    memset(&p, 0, sizeof(p));
    memset(&b, 0, sizeof(b));
}

int inpw_extra_match(uint16_t vid, uint16_t pid)
{
    int which = -1;

    if (vid == WHEEL_VID && pid == WHEEL_PID) which = EXTRA_WHEEL;
    if (vid == 0x1430 && pid == 0x0150) which = EXTRA_PORTAL;
    if (vid == 0x0E6F && pid == 0x0129) which = EXTRA_BASE;
    return which >= 0 && want[which] ? which : -1;
}

void inpw_extra_report(int which, const uint8_t *data, uint32_t bytes)
{
    switch (which) {
    case EXTRA_WHEEL:
        if (wheel_decode(data, bytes, &wr.state)) wr.reporting = true;
        break;
    case EXTRA_PORTAL:
        if (portal_status(data, bytes, &pr.slots)) pr.reporting = true;
        if (portal_block(data, bytes, &pr.slot, &pr.block, pr.data)) pr.have_block = true;
        break;
    case EXTRA_BASE: {
        input_base_figure figures[INPUT_BASE_FIGURES];
        int n = base_figures(data, bytes, br.asked, figures);
        if (n >= 0) {
            memcpy(br.figures, figures, sizeof(figures));
            br.count = n;
            br.reporting = true;
        }
        if (base_changed(data, bytes)) br.ask_now = true;
        break;
    }
    }
}

/* The next force feedback report waiting, if any. */
static void send_forces(void)
{
    uint8_t report[WHEEL_OUTPUT_BYTES];

    if (w.force_dirty) {
        wheel_ff_constant(report, w.force);
        if (inpw_hid_extra_write(EXTRA_WHEEL, 0, report, sizeof(report))) w.force_dirty = false;
    } else if (w.spring_next < w.spring_count) {
        if (inpw_hid_extra_write(EXTRA_WHEEL, 0, w.spring_cmd[w.spring_next], WHEEL_OUTPUT_BYTES)) w.spring_next++;
    }
}

/* The receiver is linked to the wheel by two feature reports. */
static void wheel_update(bool idle)
{
    uint8_t cmd[WHEEL_FEATURE_BYTES];

    switch (w.step) {
    case 0:
        wheel_cmd_init(cmd);
        if (inpw_hid_extra_write(EXTRA_WHEEL, HID_REPORT_FEATURE, cmd, sizeof(cmd))) {
            w.step = 1;
            w.waited = inpw_now_ms();
        }
        break;
    case 1: {
        if (!idle) {
            w.waited = inpw_now_ms(); /* the wait starts when the first has gone */
            return;
        }
        if (inpw_now_ms() - w.waited < WHEEL_LINK_WAIT_MS) return;
        uint32_t t = (uint32_t)OSGetTick(); /* any address will do */
        wheel_cmd_address(cmd, (uint8_t)t, (uint8_t)(t >> 8));
        if (inpw_hid_extra_write(EXTRA_WHEEL, HID_REPORT_FEATURE, cmd, sizeof(cmd))) w.step = 2;
        break;
    }
    case 2:
        if (!idle) return;
        if (wheel_log) wheel_log("Wii wheel: set up\n");
        w.step = 3;
        /* what was asked for before it was there */
        w.force_dirty = w.force != 0;
        w.spring_next = 0;
        break;
    default:
        send_forces();
        break;
    }
}

static bool portal_send(char letter, const uint8_t *args, size_t count)
{
    uint8_t out[TOY_PACKET];

    portal_command(out, letter, args, count);
    /* the portal takes its commands as SET_REPORT */
    return inpw_hid_extra_write(EXTRA_PORTAL, HID_REPORT_OUTPUT, out, sizeof(out));
}

static void portal_update(void)
{
    static const uint8_t on = 1;

    if (p.setup == 0) {
        if (portal_send('R', NULL, 0)) p.setup = 1;
    } else if (p.setup == 1) {
        if (portal_send('A', &on, 1)) p.setup = 2;
    } else if (p.color_dirty) {
        if (portal_send('C', p.color, 3)) p.color_dirty = false;
    } else if (p.want_block) {
        if (portal_send('Q', p.ask, 2)) p.want_block = false;
    }
}

static bool base_send(uint8_t command, const uint8_t *data, size_t count)
{
    uint8_t out[TOY_PACKET];

    base_command(out, command, b.sequence, data, count);
    if (!inpw_hid_extra_write(EXTRA_BASE, 0, out, sizeof(out))) return false;
    b.sequence++;
    return true;
}

static void base_update(void)
{
    /* The base answers nothing until it has been sent this text.  Dolphin's
     * base ignores it, so this is the one part not taken from there. */
    static const uint8_t hello[] = "(c) Disney 2013";
    bool ask_now;

    if (!b.active) {
        if (base_send(0x80, hello, sizeof(hello) - 1)) {
            b.active = true;
            inpw_hid_lock();
            br.ask_now = true;
            inpw_hid_unlock();
        }
        return;
    }
    for (int i = 0; i < 3; i++)
        if (b.color_dirty[i]) {
            uint8_t data[4] = {(uint8_t)(i + 1), b.color[i][0], b.color[i][1], b.color[i][2]};
            if (base_send(0x90, data, sizeof(data))) b.color_dirty[i] = false;
            return;
        }
    inpw_hid_lock();
    ask_now = br.ask_now;
    inpw_hid_unlock();
    if (ask_now || inpw_now_ms() - b.asked_at >= BASE_ASK_MS) {
        /* the reply is matched by this, and may come before the call returns */
        inpw_hid_lock();
        br.asked = b.sequence;
        br.ask_now = false;
        inpw_hid_unlock();
        if (base_send(0xA1, NULL, 0)) b.asked_at = inpw_now_ms();
    }
}

void inpw_extra_update(void)
{
    for (int which = 0; which < EXTRA_COUNT; which++) {
        uint32_t now;
        bool idle;

        if (!inpw_hid_extra_get(which, &now, &idle)) {
            if (!here[which]) continue;
            here[which] = false;
            inpw_hid_lock();
            if (which == EXTRA_WHEEL) wr.reporting = false;
            if (which == EXTRA_PORTAL) pr.reporting = false;
            if (which == EXTRA_BASE) br.reporting = false;
            inpw_hid_unlock();
            continue;
        }
        if (!here[which] || now != gen[which]) {
            /* plugged in, or plugged in again: start over */
            here[which] = true;
            gen[which] = now;
            inpw_hid_lock();
            if (which == EXTRA_WHEEL) wr.reporting = false;
            if (which == EXTRA_PORTAL) pr.reporting = pr.have_block = false;
            if (which == EXTRA_BASE) br.reporting = false;
            inpw_hid_unlock();
            if (which == EXTRA_WHEEL && wheel_log) wheel_log("Wii wheel: receiver plugged in\n");
            if (which == EXTRA_PORTAL && toys_log) toys_log("Skylanders portal: plugged in\n");
            if (which == EXTRA_BASE && toys_log) toys_log("Infinity base: plugged in\n");
            if (which == EXTRA_WHEEL) w.step = 0;
            if (which == EXTRA_PORTAL) p.setup = 0;
            if (which == EXTRA_BASE) {
                b.active = false;
                b.sequence = 0;
            }
        }
        if (which == EXTRA_WHEEL) wheel_update(idle);
        if (!idle) continue;
        if (which == EXTRA_PORTAL) portal_update();
        if (which == EXTRA_BASE) base_update();
    }
}

/* A wheel left pushing would go on after the app is gone. */
int inpw_extra_farewell(int which, uint8_t out[2][WHEEL_OUTPUT_BYTES])
{
    uint8_t off[2][WHEEL_OUTPUT_BYTES];

    if (which != EXTRA_WHEEL || w.step != 3 || (!w.force && !w.spring)) return 0;
    wheel_ff_constant(out[0], 0);
    wheel_ff_autocenter(off, 0);
    memcpy(out[1], off[0], WHEEL_OUTPUT_BYTES);
    return 2;
}

#ifdef HAVE_WHEEL
bool INPUT_WheelConnected(void)
{
    return wr.reporting;
}

bool INPUT_WheelState(input_wheel *out)
{
    wheel_report r;
    bool ok;

    inpw_hid_lock();
    ok = wr.reporting;
    r = wr.state;
    inpw_hid_unlock();
    if (!ok) return false;
    if (out) {
        out->steering = (int16_t)(r.position - 512);
        out->accelerator = r.accelerator;
        out->brake = r.brake;
        out->buttons = r.buttons;
        out->flags = r.flags;
    }
    return true;
}

void INPUT_WheelForce(int strength)
{
    if (strength > 127) strength = 127;
    if (strength < -127) strength = -127;
    if (strength == w.force) return;
    w.force = strength;
    w.force_dirty = true;
}

void INPUT_WheelAutocenter(uint16_t strength)
{
    w.spring = strength;
    w.spring_count = wheel_ff_autocenter(w.spring_cmd, strength);
    w.spring_next = 0;
}

void INPUT_WheelSetLog(int (*print)(const char *fmt, ...))
{
    wheel_log = print;
}
#endif

#ifdef HAVE_TOYS
bool INPUT_PortalConnected(void)
{
    return pr.reporting;
}

uint16_t INPUT_PortalFigures(void)
{
    return pr.reporting ? pr.slots : 0;
}

void INPUT_PortalColor(uint8_t r, uint8_t g, uint8_t blue)
{
    p.color[0] = r;
    p.color[1] = g;
    p.color[2] = blue;
    p.color_dirty = true;
}

bool INPUT_PortalReadBlock(int slot, int block)
{
    if (!pr.reporting || p.want_block || slot < 0 || slot > 15 || block < 0 || block > 63) return false;
    p.ask[0] = (uint8_t)(0x10 | slot);
    p.ask[1] = (uint8_t)block;
    p.want_block = true;
    return true;
}

bool INPUT_PortalBlock(int *slot, int *block, uint8_t data[16])
{
    bool have;

    inpw_hid_lock();
    have = pr.have_block;
    pr.have_block = false;
    if (have) {
        if (slot) *slot = pr.slot;
        if (block) *block = pr.block;
        if (data) memcpy(data, pr.data, 16);
    }
    inpw_hid_unlock();
    return have;
}

bool INPUT_BaseConnected(void)
{
    return br.reporting;
}

int INPUT_BaseFigures(input_base_figure *out, int max)
{
    int count = 0;

    inpw_hid_lock();
    if (br.reporting) {
        count = br.count;
        for (int i = 0; out && i < count && i < max; i++)
            out[i] = br.figures[i];
    }
    inpw_hid_unlock();
    return count;
}

void INPUT_BaseColor(int position, uint8_t r, uint8_t g, uint8_t blue)
{
    if (position < 1 || position > 3) return;
    b.color[position - 1][0] = r;
    b.color[position - 1][1] = g;
    b.color[position - 1][2] = blue;
    b.color_dirty[position - 1] = true;
}

void INPUT_ToysSetLog(int (*print)(const char *fmt, ...))
{
    toys_log = print;
}
#endif
#endif
