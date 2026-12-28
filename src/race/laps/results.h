/*
 * results.h — the last races flown to the end, to compare them.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_RESULTS_H
#define WHOOPGATES_RESULTS_H

#define WG_RESULTS 4            /* one more than are told below each other (race/board.h): the last one is told as the finish at first */

/* ms. total: the whole time; best: its best lap's, 0: none is known well enough */
typedef struct { double total, best; } wg_result;

/* flown: how many races, each one's number is its place, from 1 on. All zero: none */
typedef struct { int flown; wg_result kept[WG_RESULTS]; } wg_results;

void wg_results_add(wg_results *r, wg_result is);

/* That of a race by its number: one of the last WG_RESULTS. */
const wg_result *wg_results_of(const wg_results *r, int race);

#endif
