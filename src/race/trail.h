/*
 * trail.h — where the drone was lately, seen from one gate's marker.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TRAIL_H
#define WHOOPGATES_TRAIL_H

#include <stdint.h>

#define WG_TRAIL 64             /* about a second of pictures */

/* at: on the marker's axes, for who faces it: x right, y down, z away; mm. In front of the marker z is less than 0 */
typedef struct { int64_t ms; double at[3]; } wg_sight;
typedef struct { int n; wg_sight sight[WG_TRAIL]; } wg_trail;           /* n: how many there have been. All zero: none */

void wg_trail_add(wg_trail *t, const wg_sight *s);

/* How far it was from the marker, mm. */
double wg_sight_away(const wg_sight *s);

/* The last sight, or one so many before it. NULL: it is not kept, or there was none. */
const wg_sight *wg_trail_back(const wg_trail *t, int before);

/* The sights from one time to another, the last one first. How many. */
int wg_trail_between(const wg_trail *t, int64_t from, int64_t to, const wg_sight *out[WG_TRAIL]);

#endif
