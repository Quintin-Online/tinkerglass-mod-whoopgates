/*
 * heading.h — a few words near the upper edge of the picture, and what belongs to them below.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_HEADING_H
#define WHOOPGATES_HEADING_H

#include "draw/canvas.h"
#include "race/told.h"

/* The tone is the words' own; what belongs to them is white. picture: where the camera's picture is on the canvas */
void wg_heading_draw(const wg_told *t, const wg_canvas *c, wg_box picture);

#endif
