/*
 * guide.h — Calibrate lens over the live picture: a frame round every part of it that is still to be seen, the next one
 * brighter, and a card with what is to be done, how far off the page is and how many parts are done.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_GUIDE_H
#define WHOOPGATES_GUIDE_H

#include "see/picture/panel.h"
#include "tg_ui.h"

/* todo: what wg_calibration_see says, or -1: there is no picture. seen, fresh: a bit for each part (lens/calibrate.h),
 * fresh: seen just now. next: the part to go to, or -1. distance_pct: as wg_calibration has it, or 0. */
typedef struct { unsigned seen, fresh; int next, todo, distance_pct; } wg_guide;

const char *wg_guide_text(const wg_guide *g);
void wg_guide_draw(tg_ui *ui, const wg_video *v, const wg_guide *g);

#endif
