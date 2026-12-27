/*
 * search.h — looks for markers in the whole picture, beside everything else: a thread that rests between two
 * searches.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SEARCH_H
#define WHOOPGATES_SEARCH_H

#include "fly/follow/look.h"

typedef struct wg_search wg_search;
wg_search *wg_search_begin(void);               /* until the process ends; NULL: the log says why */
int wg_search_take(wg_search *s, wg_sighting *out);     /* 1 with the last search's markers, once; else 0. Never waits. */

#endif
