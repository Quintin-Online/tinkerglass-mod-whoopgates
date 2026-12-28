/*
 * box.h — a filled box over the video.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_BOX_H
#define WHOOPGATES_BOX_H

#include "draw/canvas.h"

/* round: its corners' radius, pixels; alpha: 0 to 1 */
void wg_box_fill(const wg_canvas *c, wg_box box, int round, uint32_t rgb, double alpha);

#endif
