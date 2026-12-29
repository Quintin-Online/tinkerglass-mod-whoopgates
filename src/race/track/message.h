/*
 * message.h — what the pilot is told of learning a track: that it begins, and that the track is ready.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_MESSAGE_H
#define WHOOPGATES_MESSAGE_H

#include "race/told.h"

/* what: 0 when there is nothing to tell; since: from when on it is told, ms, 0: not yet */
enum { WG_NO_MESSAGE, WG_LEARNING, WG_READY };
typedef struct { int what; int64_t since; } wg_message;

/* This is to be told next, in place of what was. */
void wg_message_tell(wg_message *m, int what);

/* The time goes on. seen: the pilot can see it now; from then on it is told, for WG_NEWS_MS */
void wg_message_wait(wg_message *m, int seen, int64_t ms);

/* Its words, for a track of so many gates. 0: nothing is told now */
int wg_message_words(const wg_message *m, int gates, wg_told *out);

#endif
