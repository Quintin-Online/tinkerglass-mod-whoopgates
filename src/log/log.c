// SPDX-License-Identifier: AGPL-3.0-or-later
#include "log/log.h"

#include <stdarg.h>

#include "app.h"
#include "tgc.h"

/* The arguments behind format go to the log with this level (tgc.h). */
#define TELL(level) do { va_list rest; va_start(rest, format); tgc_vlog(level, WG_APP, format, rest); va_end(rest); } while (0)

void wg_log_info(const char *format, ...) { TELL('I'); }
void wg_log_warning(const char *format, ...) { TELL('W'); }
void wg_log_error(const char *format, ...) { TELL('E'); }
