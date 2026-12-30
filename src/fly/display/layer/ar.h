/*
 * ar.h — DJI's AR service (dji_arhome), which owns the overlay layer while it runs.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_AR_H
#define WHOOPGATES_AR_H

#include <signal.h>

/* Stops it and waits for that, or until *end. ours: an earlier run of ours was killed and may have left it stopped.
 * 0, or -1: the log says why, unless *end. */
int wg_ar_stop(int wait_ms, int ours, const volatile sig_atomic_t *end);

/* Starts it again, if wg_ar_stop stopped it: another mod that did gives it back itself. */
void wg_ar_start(void);

#endif
