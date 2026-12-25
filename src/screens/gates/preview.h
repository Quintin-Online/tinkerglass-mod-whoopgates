/*
 * preview.h — a gate beside its AprilTag's sheet, as the pilot in front of it sees them.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PREVIEW_H
#define WHOOPGATES_PREVIEW_H

#include "course/course.h"
#include "fly/draw/neon.h"

/* Gate i, all sizes to the same scale, in the middle of an empty canvas. */
void wg_preview_draw(const wg_canvas *c, const wg_course *course, int i);

#endif
