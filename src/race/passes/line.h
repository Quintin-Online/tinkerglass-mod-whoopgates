/*
 * line.h — when the drone was at a line some way before a gate, for the clock: there the marker is still read, at the gate it is not.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LINE_H
#define WHOOPGATES_LINE_H

#include "race/passes/trail.h"

/* The time, ms: from the sights there, or from those nearest to it; at worst it is the time of the nearest one. The trail is not empty. */
double wg_line_when(const wg_trail *t);

#endif
