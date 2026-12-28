/*
 * turning.h — everything that is followed is seen turned when the camera turns.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TURNING_H
#define WHOOPGATES_TURNING_H

#include "fly/follow/flight.h"

/* How long it is since the camera's turn was told last, ms, at ms; 0: not yet, or that is no later. */
double wg_flight_since(const wg_flight *f, int64_t ms);

/* The camera turned since the last picture, up to the one taken at ms. turn: what that does to a point seen from the camera (see/swing/swing.h); NULL: not known, it goes on as it did, slower and slower.
 * To be told before what is found in that picture. */
void wg_flight_turn(wg_flight *f, const double *turn, int64_t ms);

/* The gate of a place (its marker's number - 1) as it looks, and where its marker is at ms or would be, the camera turning on. 0, or -1: there is none to draw. */
int wg_flight_gate(const wg_flight *f, int place, int64_t ms, wg_gate *gate, wg_pose *pose);

#endif
