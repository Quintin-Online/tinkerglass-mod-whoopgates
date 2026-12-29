/*
 * told.h — one thing that is told beside or over the picture: a word and a number or a time.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TOLD_H
#define WHOOPGATES_TOLD_H

#include <stdint.h>

/* label: empty when there is nothing to tell. tone: how the value is to look; WG_BAD: the label too; WG_LOW: it is running out */
enum { WG_PLAIN, WG_GOOD, WG_BAD, WG_LOW };
typedef struct { char label[16], value[12]; int tone; } wg_told;

#define WG_NEWS_MS 3000         /* so long news and what is told over the picture are told */

void wg_tell(wg_told *t, const char *label, int tone);
void wg_tell_count(wg_told *t, const char *label, int count, int tone);
void wg_tell_gates(wg_told *t, const char *label, int gates, int tone);

/* A time, ms; none, 0, is not told. */
void wg_tell_time(wg_told *t, const char *label, double ms, int tone);

/* A clock that runs, hundredths of a second; the second one without minutes. */
void wg_tell_clock(wg_told *t, const char *label, double hundredths);
void wg_tell_seconds(wg_told *t, const char *label, double hundredths, int tone);

/* What came at since is still to be told at ms. */
int wg_told_yet(int64_t since, int64_t ms, int64_t so_long);

#endif
