/*
 * preview.h — a gate and its AprilTag's sheet, as the pilot in front of it sees them.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PREVIEW_H
#define WHOOPGATES_PREVIEW_H

#include "course/course.h"
#include "fly/draw/neon.h"

/* Gate i on an empty canvas: all sizes to the same scale, and with the gate above or below to a smaller one. */
void wg_preview_draw(const wg_canvas *c, const wg_course *course, int i);

#endif
