/*
 * path.h — where the drone goes through the plane of a gate: the camera loses the marker before that, so the last sights say it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PATH_H
#define WHOOPGATES_PATH_H

#include "race/passes/trail.h"

/* The last sights, which say how it flies, the last one first. How many; 0 of an empty trail. */
int wg_path_sights(const wg_trail *t, const wg_sight *out[WG_TRAIL]);

/* at: where it meets the plane, on the marker's axes, mm. 0, or -1: it was not coming nearer, or that is too long after the last sight to be known. */
int wg_path_end(const wg_trail *t, double at[2]);

#endif
