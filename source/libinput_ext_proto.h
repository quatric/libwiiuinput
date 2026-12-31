/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The extension bytes of the accessories in input_wii.h.  No libogc
 * code, so the host tests build it too.  Layouts from the Dolphin emulator
 * (Source/Core/Core/HW/WiimoteEmu/Extension). */
#ifndef LIBINPUT_EXT_PROTO_H
#define LIBINPUT_EXT_PROTO_H

#include <stddef.h>

#include "input_ext.h"

/* The type from the 6-byte identifier at 0xa400fa. */
input_ext_type ext_identify(const uint8_t id[6]);
/* `n` extension bytes of a report, 6 or more. */
void ext_decode(input_ext_type type, const uint8_t *b, size_t n, input_extension *out);

#endif
