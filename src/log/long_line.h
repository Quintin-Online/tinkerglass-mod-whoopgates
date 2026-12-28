/*
 * long_line.h — a text for the log that is put together piece by piece. What has no room is cut off.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LONG_LINE_H
#define WHOOPGATES_LONG_LINE_H

#include "tg_contract.h"

/* n: how long the text is. All zero: empty */
typedef struct { int n; char text[TG_LIMIT_LOG_LINE]; } wg_long_line;

/* As printf, behind what is there. */
void wg_long_line_add(wg_long_line *l, const char *format, ...) __attribute__((format(printf, 2, 3)));

#endif

