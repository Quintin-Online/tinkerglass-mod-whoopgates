/*
 * centred.h — words from the middle of the picture to both sides.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_CENTRED_H
#define WHOOPGATES_CENTRED_H

#include "draw/canvas.h"

/* picture: where the camera's picture is on the canvas; line: what they stand on, y */
void wg_centred_draw(const char *text, double line, int high, uint32_t rgb, const wg_canvas *c, wg_box picture);

#endif
