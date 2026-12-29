/*
 * look.h — one search for markers in the whole picture on the panel, by turns at its size and at half of it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LOOK_H
#define WHOOPGATES_LOOK_H

#include <stddef.h>
#include <stdint.h>

#include "see/markers/find.h"
#include "see/picture/panel.h"

#define WG_MARKS 32             /* in one picture */
typedef struct { int n, w, h, half; double took_ms, all_ms, copy_ms; int torn; wg_mark mark[WG_MARKS]; } wg_sighting;   /* w, h: the picture's; half: it was searched at half its size; took_ms: of the processor's time; all_ms: with what it waited for the processor; copy_ms: of all_ms, taking the picture; torn: it holds rows of two pictures (see/picture/torn.h), not known at half its size */

/* room: for what is read of the picture, so many bytes; turn: searches so far, up to one at full size. All zero: closed */
typedef struct { wg_panel *panel; wg_finder *finder; uint8_t *room; size_t size; int turn; } wg_look;

/* 0; -1: the panel cannot be read, the log says why; -2: no memory */
int wg_look_open(wg_look *l);

/* 0, or -1 when there is no picture. */
int wg_look_take(wg_look *l, wg_sighting *out);

void wg_look_close(wg_look *l);

#endif
