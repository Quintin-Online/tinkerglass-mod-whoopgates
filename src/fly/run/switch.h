/*
 * switch.h — the file by which one Show gates runs at a time; the console's switch reads it too (mod.json, state).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SWITCH_H
#define WHOOPGATES_SWITCH_H

#include <sys/types.h>

pid_t wg_switch_running(const char *file);      /* another program that runs, or 0 */
/* Whether one that no longer runs left the file since the goggles started: it was killed, and what it changed in the
 * system is still so. After a restart it is not. */
int wg_switch_killed(const char *file);
int wg_switch_on(const char *file);             /* this program runs. 0, or -1 */

#endif
