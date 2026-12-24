/*
 * frame.h — a screen of Whoop Gates: the console's card with rows under a title.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FRAME_H
#define WHOOPGATES_FRAME_H

#include "tg_ui.h"

typedef struct {
    const char *title;
    const char *note;           /* what has to be put right, or "" */
    const tg_ui_item *rows;
    int n, sel;
    const char *back;           /* what BACK does */
} wg_frame;

void wg_frame_show(tg_ui *ui, const wg_frame *f);

#endif