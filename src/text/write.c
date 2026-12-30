// SPDX-License-Identifier: AGPL-3.0-or-later
#include "text/write.h"

#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>

#include "log/log.h"

void wg_write(char *out, size_t room, const char *format, ...) {
    static atomic_flag told = ATOMIC_FLAG_INIT;
    va_list rest;
    va_start(rest, format);
    const int wanted = vsnprintf(out, room, format, rest);
    va_end(rest);
    if (wanted < 0) out[0] = 0;
    if ((wanted < 0 || (size_t)wanted >= room) && !atomic_flag_test_and_set(&told)) wg_log_warning("a text %s: %s", wanted < 0 ? "cannot be written" : "is cut off", out);
}
