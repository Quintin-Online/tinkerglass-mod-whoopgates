/*
 * overlay.h — the gates over the camera's picture: what is drawn, and whether any of it is on the panel.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_OVERLAY_H
#define WHOOPGATES_OVERLAY_H

#include "fly/display/drawn/places.h"
#include "fly/display/layer/pane.h"
#include "fly/follow/flight.h"
#include "fly/run/cost.h"
#include "race/board.h"
#include "see/picture/panel.h"

/* shown: gates on the panel now; lit: there is something on it; place: wg_overlay_place's. All zero: closed */
typedef struct { wg_pane *pane; wg_canvas canvas; wg_places places; int shown, lit, place; } wg_overlay;

/* What is shown of a race. signs: what stands above the gates; board: what is told beside it; heading: what is told over the picture; menu: where the tinkerglass menu is, which nothing is drawn over. NULL: not. calls: what is called out, as wg_timed_calls */
typedef struct { const wg_signs *signs; const wg_board *board; const wg_told *heading; const wg_box *menu; int calls; } wg_shown_race;

/* Where it is among the display's layers (wg_panel_place), now and when it is opened: to be told before that. */
void wg_overlay_place(wg_overlay *o, int place);

/* Opens it for a panel of w x h, unless it is that already. 0, or -1: it cannot be shown. */
int wg_overlay_fit(wg_overlay *o, int w, int h);

/* Shows the gates as they stand when the panel shows them, and the race. */
void wg_overlay_draw(wg_overlay *o, const wg_flight *f, const wg_video *v, const wg_shown_race *race, wg_cost *cost);

/* Shows nothing any more: there is no picture. */
void wg_overlay_clear(wg_overlay *o, wg_cost *cost);

void wg_overlay_close(wg_overlay *o);

#endif
