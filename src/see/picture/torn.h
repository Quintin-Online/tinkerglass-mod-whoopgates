/*
 * torn.h — whether a copy of the panel's picture holds rows of two pictures: the next one can be written into the
 * same memory while it is copied. Told from some of its rows, read from the memory before and after the copy.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TORN_H
#define WHOOPGATES_TORN_H

#include "see/picture/panel.h"

#define WG_TORN_EVERY 16        /* one of so many of the picture's rows is looked at */
#define WG_TORN_ROWS(rows) (((rows) + WG_TORN_EVERY - 1) / WG_TORN_EVERY)

/* These rows of the whole picture, one after the other. 0, or -1. */
int wg_torn_rows(wg_panel *p, const wg_video *v, uint8_t *to);

/* 1 when of the rows that changed the copy holds some as before and some as after. copy: rows of w bytes, all of them. */
int wg_torn(const uint8_t *before, const uint8_t *copy, const uint8_t *after, int w, int rows);

#endif
