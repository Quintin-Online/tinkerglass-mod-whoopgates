/*
 * cost.h — how long each step of showing the gates takes, for the log.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_COST_H
#define WHOOPGATES_COST_H

#include <stdint.h>

enum { WG_LOOK, WG_TRACK, WG_DRAW, WG_SHOW, WG_SEARCH, WG_SEARCHED, WG_COPY, WG_WHOLE, WG_WORK, WG_STEPS };
/* WG_SEARCHED: a search with what it waited for the processor; WG_COPY: of that, taking its picture; WG_WHOLE: a picture but for the look; WG_WORK: of that, not waited */
/* wanted, read: markers looked for in each picture, and found there; got: the last one was. usual: what a step usually takes, ms; not counted anew. longest: the time following took longest: ms, of those the processor's, and in how many places and pixels it looked.
 * found: searches that found a marker; torn: whose picture had rows of two (see/picture/torn.h); torn_found: both */
typedef struct { int64_t since; int pictures, wanted, read, got, found, torn, torn_found, times[WG_STEPS]; double ms[WG_STEPS], usual[WG_STEPS]; struct { double ms, busy; int places, pixels; } longest; long long idle, all; } wg_cost;

double wg_cost_now(void);                       /* ms, with fractions */
double wg_cost_busy(void);                      /* the same, of this thread alone: not what it waited */
void wg_cost_add(wg_cost *c, int step, double ms);
void wg_cost_follow(wg_cost *c, double ms, double busy_ms, int places, int pixels);
void wg_cost_search(wg_cost *c, double took_ms, double all_ms, double copy_ms, int markers, int torn);
void wg_cost_marker(wg_cost *c, int again, int found);  /* a place where a marker was looked for; again: another one for the same marker */
void wg_cost_tell(wg_cost *c, int gates);       /* one line in the log, then counts anew */

#endif
