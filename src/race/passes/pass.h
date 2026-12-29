/*
 * pass.h — whether the drone flew through a gate, told from the marker's last sights once it is out of view.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PASS_H
#define WHOOPGATES_PASS_H

#include "fly/follow/flight.h"
#include "race/passes/trail.h"

/* WG_THROUGH: at the gate, also a little over or beside it: the path is not known better; WG_PAST: clearly not; WG_UNSURE: near the gate, no more is known */
enum { WG_THROUGH, WG_PAST, WG_UNSURE };
extern const char *const wg_pass_said[];                /* a verdict in words */
#define WG_AGAIN_MS 1500        /* so soon after a gate was flown through, nobody is back at it */
/* number: the marker's; ms: when the drone was at the clock's line (line.h) */
typedef struct { int number, verdict; double ms; } wg_pass;

/* n: of how many of the flight's markers there is a trail, in the order they were met; through: when its gate was flown through last, ms; 0: not yet; told: what the last pass was told from. All zero: none */
typedef struct { int n; wg_trail trail[TG_GATE_MAX]; int64_t through[TG_GATE_MAX]; wg_trail told; } wg_passes;

/* The flight begins anew. */
void wg_pass_begin(wg_passes *p);

/* Takes what the flight has seen in the picture taken at ms. */
void wg_pass_see(wg_passes *p, const wg_flight *f, int64_t ms);

/* The next marker that was lost near its gate by then. 0: none. A gate just flown through is not told of again. */
int wg_pass_next(wg_passes *p, const wg_flight *f, int64_t ms, wg_pass *out);

#endif
