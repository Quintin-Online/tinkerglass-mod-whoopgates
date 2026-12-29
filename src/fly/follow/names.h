/*
 * names.h — a turn as axis times angle has more than one name: these take the one that is wanted.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_NAMES_H
#define WHOOPGATES_NAMES_H

/* The name nearest to another turn. */
void wg_turn_nearest(double turn[3], const double to[3]);

/* The one of up to half a turn, so that a drone rolling on and on does not wind it up. */
void wg_turn_unwind(double turn[3]);

#endif
