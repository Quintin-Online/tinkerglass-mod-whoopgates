/*
 * search.h — looks for markers in the whole picture, beside everything else: a thread that rests between two
 * searches.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SEARCH_H
#define WHOOPGATES_SEARCH_H

#include "see/markers/find.h"

#define WG_MARKS 32             /* in one picture */
typedef struct { int n, w, h, half; double took_ms, all_ms, copy_ms; int torn; wg_mark mark[WG_MARKS]; } wg_sighting;   /* w, h: the picture's; half: it was searched at half its size; took_ms: of the processor's time; all_ms: with what it waited for the processor; copy_ms: of all_ms, taking the picture; torn: it holds rows of two pictures (see/picture/torn.h), not known at half its size */

typedef struct wg_search wg_search;
wg_search *wg_search_begin(void);               /* until the process ends; NULL: the log says why */
int wg_search_take(wg_search *s, wg_sighting *out);     /* 1 with the last search's markers, once; else 0. Never waits. */

#endif
