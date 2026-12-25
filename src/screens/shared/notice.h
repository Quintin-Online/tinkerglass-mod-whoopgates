/*
 * notice.h — a message over the picture, from a program that runs without a screen of its own.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_NOTICE_H
#define WHOOPGATES_NOTICE_H

#include <signal.h>

/* Waits until the console, and an app that it starts, are closed: there is one popup at a time. 0; -1: *end came first. */
int wg_notice_wait(const volatile sig_atomic_t *end);

/* Shows it until it is closed. When it cannot be shown the log says so. */
void wg_notice_show(const char *title, const char *text);

#endif
