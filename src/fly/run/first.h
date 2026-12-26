/*
 * first.h — following the gates comes before the goggles' other programs.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FIRST_H
#define WHOOPGATES_FIRST_H

/* This thread, from now on; threads it begins later take the priority too, those it had begun before stay as they are. The log says how far it went. It has to rest now and then: wg_rest. */
void wg_come_first(void);

/* After every picture: a real-time thread that never sleeps would keep its core to itself (sched(7)). */
void wg_rest(void);

#endif
