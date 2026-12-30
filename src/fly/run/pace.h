/*
 * pace.h — when to look at the panel again, so that every picture is taken once and soon, with few looks. The
 * pictures of a digital camera come in turn from several buffers; the Analog FPV mod writes each into the one on
 * the panel once it follows the camera (its view/view.c, screen_front): then nothing tells a new one, and the
 * buffer is taken as often as fields can come.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PACE_H
#define WHOOPGATES_PACE_H

#include <stdint.h>

typedef struct { uint64_t address; int64_t moved, last, every, looked; } wg_pace;      /* zeros: before the first picture */

/* Whether the panel has to be looked at, now, ms: a buffer that stays is as good as known. */
int wg_pace_look(wg_pace *p, int64_t now);

/* The panel shows the buffer at address, now, ms: 0: take it; else how long to wait before the next look, ms. */
int wg_pace_wait(wg_pace *p, uint64_t address, int64_t now);

#endif
