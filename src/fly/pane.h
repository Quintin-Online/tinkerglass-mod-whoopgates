/*
 * pane.h — what is shown over the video and under DJI's own signs: the display's GFX1 layer, which DJI's AR
 * service has to leave first (ar.h).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PANE_H
#define WHOOPGATES_PANE_H

#include "fly/neon.h"

typedef struct wg_pane wg_pane;
wg_pane *wg_pane_open(int w, int h);            /* the whole panel; NULL: the log says why */
int wg_pane_show(wg_pane *p, const wg_canvas *c);       /* 0, or -1 */
void wg_pane_close(wg_pane *p);                 /* another can be opened, of another size */

#endif