/*
 * numbers.h — the gates' numbers in the race track, each just above its gate.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_NUMBERS_H
#define WHOOPGATES_NUMBERS_H

#include "draw/neon.h"
#include "fly/follow/flight.h"
#include "race/route.h"

/* As wg_tubes_draw, for the gates of the track; next: the place of the one to be flown, whose number is bright. */
void wg_numbers_draw(const wg_flight *f, int64_t ms, const wg_route *r, int next, const wg_canvas *c, int dx, int dy);

#endif
