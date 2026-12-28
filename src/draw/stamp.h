/*
 * stamp.h — puts a drawing that was made before over what is on a canvas.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_STAMP_H
#define WHOOPGATES_STAMP_H

#include "draw/canvas.h"

/* x, y: where the drawing's upper left corner comes; what of it is beside the canvas is left out. */
void wg_stamp(const wg_canvas *c, const wg_canvas *drawing, int x, int y);

#endif
