/*
 * save.h — the sheets, made and put on the microSD card.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SAVE_H
#define WHOOPGATES_SAVE_H

#include "course/course.h"

#define WG_SHEETS_NAME 32       /* the longest name of their file */

/* paper: a place in wg_papers; name: the file's. As wg_card_save, or WG_CARD_NO_MEMORY. */
int wg_sheets_save(const wg_course *c, int paper, char name[WG_SHEETS_NAME]);

#endif
