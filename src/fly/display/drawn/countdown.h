/*
 * countdown.h — 3, 2, 1, GO in the middle of the picture.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_COUNTDOWN_H
#define WHOOPGATES_COUNTDOWN_H

#include "draw/canvas.h"

/* calls: as wg_timed_calls; picture: where the camera's picture is on the canvas */
void wg_countdown_draw(int calls, const wg_canvas *c, wg_box picture);

#endif
