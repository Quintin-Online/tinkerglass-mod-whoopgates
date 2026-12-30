/*
 * frame.h — a screen of Whoop Gates: the console's card with rows under a title, and a gate's picture under those.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FRAME_H
#define WHOOPGATES_FRAME_H

#include "course/course.h"
#include "tg_ui.h"

typedef struct {
    const char *title;
    const char *note;           /* what has to be put right, or "" */
    const tg_ui_item *rows;
    int n, sel;
    const char *back;           /* what BACK does */
    const wg_course *course;    /* the gate drawn below at most four rows is one of these, or NULL: none */
    int gate;
} wg_frame;

void wg_frame_show(tg_ui *ui, const wg_frame *f);

#endif
