/*
 * pane.h — what is shown over the video: the display's GFX1 layer, which DJI's AR
 * service has to leave first (ar.h).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PANE_H
#define WHOOPGATES_PANE_H

#include "draw/canvas.h"
#include "fly/run/cost.h"

typedef struct wg_pane wg_pane;
wg_pane *wg_pane_open(int w, int h, int place);         /* the whole panel; place: wg_panel_place; NULL: the log says why */
void wg_pane_place(wg_pane *p, int place);      /* moves it there, unless it is there; refused: the next call tries again */
int wg_pane_show(wg_pane *p, const wg_canvas *c, wg_cost *cost);       /* 0, or -1 */
void wg_pane_close(wg_pane *p);                 /* another can be opened, of another size */

#endif
