/*
 * cost.h — how long each step of showing the gates takes, for the log.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_COST_H
#define WHOOPGATES_COST_H

#include <stdint.h>

enum { WG_LOOK, WG_TRACK, WG_DRAW, WG_SHOW, WG_SEARCH, WG_SEARCHED, WG_COPY, WG_WHOLE, WG_WORK, WG_STEPS };
/* the parts of a picture's work: taking a window's pixels, reading its marker, holding one that is not read, wiping the canvas, drawing on it, copying it to the overlay, and handing that to the display */
enum { WG_COPY_IN, WG_READ, WG_HOLD, WG_WIPE, WG_TUBES, WG_COPY_OUT, WG_PUSH, WG_PARTS };
/* WG_SEARCHED: a search with what it waited for the processor; WG_COPY: of that, taking its picture; WG_WHOLE: a picture but for the look; WG_WORK: of that, not waited */
/* wanted, read: markers looked for in each picture, and found there; got: the last one was. usual: what a step usually takes, ms; not counted anew. longest: the time following took longest: ms, of those the processor's, and in how many places and pixels it looked.
 * gate: the pictures with one on the panel; late: that took longer than they come apart; known: of how many it is known what they waited for a core.
 * debug: the setting Debug log. part: this picture's work so far, ms; only with debug.
 * fetched: how often this program's memory had been fetched at the last line, stored: of these, from storage.
 * waited: what the thread had waited for a core at the last line, ms; less than 0: not known.
 * found: searches that found a marker; torn: whose picture had rows of two (see/picture/torn.h); torn_found: both */
typedef struct { int debug; int64_t since; int pictures, wanted, read, got, found, torn, torn_found, times[WG_STEPS]; double ms[WG_STEPS], usual[WG_STEPS]; struct { double ms, busy; int places, pixels; } longest; struct { int pictures, late, known; double ms, busy, waited, part[WG_PARTS]; } gate; double part[WG_PARTS]; long long idle, all; double waited; long fetched, stored; } wg_cost;

/* a picture's time, ms: by the clock, of that the processor's, and waiting for a core (less than 0: not known) */
typedef struct { double ms, busy, waited; } wg_round;

void wg_cost_add(wg_cost *c, int step, double ms);
void wg_cost_follow(wg_cost *c, double ms, double busy_ms, int places, int pixels);
double wg_cost_mark(const wg_cost *c);          /* where the first part of the work begins, for wg_cost_part */
double wg_cost_part(wg_cost *c, int part, double from);         /* the work since then went into this part. Where the next one begins */
wg_round wg_cost_begin(const wg_cost *c);                   /* where these clocks stand, for wg_cost_end */
void wg_cost_end(wg_cost *c, const wg_round *began, int gates);         /* a picture is done; gates: on the panel now */
void wg_cost_with_gate(wg_cost *c, const wg_round *took);               /* a picture with a gate */
void wg_cost_search(wg_cost *c, double took_ms, double all_ms, double copy_ms, int markers, int torn);
void wg_cost_marker(wg_cost *c, int again, int found);  /* a place where a marker was looked for; again: another one for the same marker */
int wg_cost_due(const wg_cost *c, int64_t now);         /* whether the log is to have a line now */
void wg_cost_tell(wg_cost *c, int gates);               /* a line in the log, with debug one of the pictures with a gate too, then counts anew */

#endif
