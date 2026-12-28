/*
 * cost.h — how long each step of showing the gates takes, for the log.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_COST_H
#define WHOOPGATES_COST_H

#include <stdint.h>

enum { WG_LOOK, WG_TRACK, WG_DRAW, WG_SHOW, WG_WHOLE, WG_WORK, WG_STEPS };
/* the parts of a picture's work: how the camera turned, taking a window's pixels, reading its marker, holding one that is not read, wiping the canvas, drawing on it, copying it to the overlay, and handing that to the display */
enum { WG_TURN, WG_COPY_IN, WG_READ, WG_HOLD, WG_WIPE, WG_TUBES, WG_COPY_OUT, WG_PUSH, WG_PARTS };
enum { WG_FULL, WG_HALF, WG_SIZES };            /* a search of the whole picture, at its size or at half of it */
/* WG_WHOLE: a picture but for the look; WG_WORK: of that, not waited */
/* wanted, read: markers looked for in each picture, and found there; got: the last one was. usual: what a step usually takes, ms; not counted anew. longest: the time following took longest: ms, of those the processor's, and in how many places and pixels it looked.
 * gate: the pictures with one on the panel; late: that took longer than they come apart; known: of how many it is known what they waited for a core.
 * debug: the setting Debug log. part: this picture's work so far, ms; only with debug.
 * fetched: how often this program's memory had been fetched at the last line, stored: of these, from storage.
 * waited: what the thread had waited for a core at the last line, ms; less than 0: not known.
 * unturned: pictures of which it is not known how the camera turned.
 * search: found: how many of them found a marker; took: of the processor's time, all: with what it waited for it, copy: of that, taking the picture, ms together.
 * torn: searches at full size whose picture had rows of two (see/picture/torn.h); torn_found: with a marker too */
typedef struct { int debug; int64_t since; int pictures, unturned, wanted, read, got, torn, torn_found, times[WG_STEPS]; double ms[WG_STEPS], usual[WG_STEPS]; struct { double ms, busy; int places, pixels; } longest; struct { int n, found; double took, all, copy; } search[WG_SIZES]; struct { int pictures, late, known; double ms, busy, waited, part[WG_PARTS]; } gate; double part[WG_PARTS]; long long idle, all; double waited; long fetched, stored; } wg_cost;

/* a picture's time, ms: by the clock, of that the processor's, and waiting for a core (less than 0: not known) */
typedef struct { double ms, busy, waited; } wg_round;

void wg_cost_add(wg_cost *c, int step, double ms);
void wg_cost_follow(wg_cost *c, double ms, double busy_ms, int places, int pixels);
double wg_cost_mark(const wg_cost *c);          /* where the first part of the work begins, for wg_cost_part */
double wg_cost_part(wg_cost *c, int part, double from);         /* the work since then went into this part. Where the next one begins */
double wg_cost_turn(wg_cost *c, int known, double from);         /* the same for WG_TURN; known: how the camera turned */
wg_round wg_cost_begin(const wg_cost *c);                   /* where these clocks stand, for wg_cost_end */
void wg_cost_end(wg_cost *c, const wg_round *began, int gates);         /* a picture is done; gates: on the panel now */
void wg_cost_with_gate(wg_cost *c, const wg_round *took);               /* a picture with a gate */
void wg_cost_search(wg_cost *c, int size, double took_ms, double all_ms, double copy_ms, int markers, int torn);
void wg_cost_marker(wg_cost *c, int again, int found);  /* a place where a marker was looked for; again: another one for the same marker */
int wg_cost_due(const wg_cost *c, int64_t now);         /* whether the log is to have a line now */
void wg_cost_tell(wg_cost *c, int gates);               /* two lines in the log, with debug two of the pictures with a gate and one of the camera's turn too, then counts anew */

#endif
