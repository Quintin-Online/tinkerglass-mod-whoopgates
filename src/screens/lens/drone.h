/*
 * drone.h — a drone in front of the calibration page, seen by who holds it, and an arrow for the way it is to be moved.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_DRONE_H
#define WHOOPGATES_DRONE_H

#include "fly/draw/neon.h"

/* todo: what wg_calibration_see says (lens/calibrate.h) */
void wg_drone_draw(const wg_canvas *c, wg_box within, int todo);

#endif
