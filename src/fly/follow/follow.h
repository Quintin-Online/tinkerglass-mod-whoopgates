/*
 * follow.h — reads the known markers, each in its own small part of the picture.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FOLLOW_H
#define WHOOPGATES_FOLLOW_H

#include <stdint.h>

#include "fly/follow/flight.h"
#include "fly/run/cost.h"
#include "see/markers/find.h"
#include "see/picture/panel.h"
#include "see/swing/swing.h"

/* One marker, in the pixels of its window; ms: when they were on the panel. 1 when it was read. */
int wg_follow_part(wg_flight *f, const wg_window *w, const wg_part *p, wg_finder *finder, int64_t ms, wg_cost *cost);

/* All of them, where the camera's turn since the last picture took them. swing: begun for pictures like v; room: for a whole picture; ms: when v is on the panel */
void wg_follow(wg_flight *f, wg_swing *swing, wg_panel *panel, const wg_video *v, wg_finder *finder, uint8_t *room, int64_t ms, wg_cost *cost);

#endif
