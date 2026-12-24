/*
 * overlay.h — the gates over the camera's picture: what is drawn, and whether any of it is on the panel.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_OVERLAY_H
#define WHOOPGATES_OVERLAY_H

#include "fly/cost.h"
#include "fly/flight.h"
#include "fly/pane.h"
#include "see/panel.h"

/* shown: gates on the panel now. All zero: closed */
typedef struct { wg_pane *pane; wg_canvas canvas; int shown; } wg_overlay;

/* Opens it for a panel of w x h, unless it is that already. 0, or -1: it cannot be shown. */
int wg_overlay_fit(wg_overlay *o, int w, int h);

/* Shows the gates as they stand when the panel shows them; v: NULL without a picture, then none. */
void wg_overlay_draw(wg_overlay *o, const wg_flight *f, const wg_video *v, wg_cost *cost);

void wg_overlay_close(wg_overlay *o);

#endif
