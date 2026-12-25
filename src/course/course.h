/*
 * course.h — the gates to print, and what a printed marker says: its number stands for what the gate looks
 * like, so the goggles need nothing but the sheet to show it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_COURSE_H
#define WHOOPGATES_COURSE_H

#include <stdint.h>

#include "tg_whoopgates_contract.h"

/* What the user picks for a gate. */
enum { WG_SHAPE, WG_SIZE, WG_COLOUR, WG_SIDE, WG_PICKS };
typedef struct { const char *label; const char *const *words; int n; } wg_list;
extern const wg_list wg_lists[WG_PICKS];

typedef struct { int pick[WG_PICKS]; } wg_gate;         /* places in wg_lists */
typedef struct { int n; wg_gate gate[TG_GATE_MAX]; } wg_course;

/* As many different looks as there can be, one after the other: the next colour, then the next shape, size and side. n stays. */
void wg_course_fill(wg_course *c);

/* The colour a gate is drawn in, 0xRRGGBB. */
uint32_t wg_gate_rgb(const wg_gate *g);

/* How many gates before gate i (from 0) look the same. */
int wg_course_alike(const wg_course *c, int i);

/* Gate i's marker. Gates that look the same have different ones; after TG_GATE_ALIKE of them they start over. */
int wg_course_marker(const wg_course *c, int i);

/* The gate of a marker. 0, or -1 when it is not a gate's. */
int wg_gate_of(int marker, wg_gate *out);

#endif
