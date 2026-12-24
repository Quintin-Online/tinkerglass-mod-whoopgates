/*
 * sheet.h — the sheets to print: a page with its marker for each gate, then the lens calibration.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SHEET_H
#define WHOOPGATES_SHEET_H

#include <stddef.h>

#include "course/course.h"

extern const char *const wg_papers[TG_PAPER_NAMES_COUNT];

/* The sheets as a PDF file, for the caller to free, and its length; NULL without memory for it.
 * paper: a place in wg_papers. */
char *wg_sheets(const wg_course *c, int paper, size_t *n);

#endif
