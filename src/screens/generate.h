/*
 * generate.h — the Generate Gates screen: the paper, and where the sheets go.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_GENERATE_H
#define WHOOPGATES_GENERATE_H

#include "course/course.h"
#include "tg_ui.h"

/* 0 when the user goes back, -1 when they leave the console. */
int wg_generate(tg_ui *ui, const wg_course *c);

#endif
