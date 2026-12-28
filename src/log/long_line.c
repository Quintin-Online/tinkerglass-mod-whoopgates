// SPDX-License-Identifier: AGPL-3.0-or-later
#include "log/long_line.h"

#include <stdarg.h>
#include <stdio.h>

void wg_long_line_add(wg_long_line *l, const char *format, ...) {
    const int room = (int)sizeof l->text - l->n;
    va_list rest;
    va_start(rest, format);
    const int wanted = vsnprintf(l->text + l->n, (size_t)room, format, rest);
    va_end(rest);
    if (wanted > 0) l->n += wanted < room ? wanted : room - 1;
}
