/*
 * chase.h — which gate is to be flown through in Chase the Gates, and which after it: by chance.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_CHASE_H
#define WHOOPGATES_CHASE_H

/* gates: so many there are to choose from, 0: none is chosen; now, then: their places in the track; luck: what chance comes from. All zero: nothing is chased */
typedef struct { int gates, now, then; unsigned luck; } wg_chase;

/* The first two. luck: another one each time */
void wg_chase_begin(wg_chase *c, int gates, unsigned luck);

/* Whether the gate at that place counts now. When none is chosen each one does. */
int wg_chase_wants(const wg_chase *c, int place);

/* That one was flown through: the one after it is next. */
void wg_chase_next(wg_chase *c);

#endif
