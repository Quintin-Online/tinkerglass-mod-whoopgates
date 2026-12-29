/*
 * window.h — in which parts of the picture the known markers are looked for.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_WINDOW_H
#define WHOOPGATES_WINDOW_H

#include "fly/follow/flight.h"

/* Where to look for the known markers at ms. How many of the at most max. */
int wg_windows(const wg_flight *f, int64_t ms, wg_window *out, int max);

#endif
