/*
 * others.h — the goggles' real-time threads, for the log: they come before this program (first.h), so it may have to wait for them.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_OTHERS_H
#define WHOOPGATES_OTHERS_H

typedef struct wg_others wg_others;
/* What they have done so far; NULL: no memory. It reads a file for each thread there is, about 0.1 s. */
wg_others *wg_others_begin(void);
/* A line in the log: what those that are still there did since, the most first, and how many cores this thread may use. Frees o, which may be NULL. */
void wg_others_tell(wg_others *o);

#endif
