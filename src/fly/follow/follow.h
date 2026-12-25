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

/* room: for a whole picture; ms: when v is on the panel */
void wg_follow(wg_flight *f, wg_panel *panel, const wg_video *v, wg_finder *finder, uint8_t *room, int64_t ms, wg_cost *cost);

#endif
