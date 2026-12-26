/*
 * clock.h — how long this thread has worked and waited.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_CLOCK_H
#define WHOOPGATES_CLOCK_H

double wg_clock_now(void);      /* ms, with fractions */
double wg_clock_busy(void);     /* the same, of this thread alone: not what it waited */
double wg_clock_waited(void);   /* how long this thread has waited for a core, though it had work, ms; less than 0: the kernel does not tell */

#endif
