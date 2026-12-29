/*
 * numbers.h — the gates' numbers in the race track, each just above its gate, and the finish's flags in the place of its one.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_NUMBERS_H
#define WHOOPGATES_NUMBERS_H

#include "draw/canvas.h"
#include "fly/follow/flight.h"
#include "race/race.h"

#define WG_NUMBER_HIGH 106.0    /* pixels, at most: so it is not in the way nearby */

/* As wg_tubes_draw, for the gates of the track; the next one's is bright. */
void wg_numbers_draw(const wg_flight *f, int64_t ms, const wg_signs *s, const wg_canvas *c, int dx, int dy);

#endif
