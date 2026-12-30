// SPDX-License-Identifier: AGPL-3.0-or-later
#include "log/log.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "app.h"
#include "tg_contract.h"
#include "tgc.h"

#define REASON 64               /* the longest of bionic and glibc have about 50 characters */
#define BEFORE 64               /* the time, the level, the name and the number tgc_vlog puts before a line: about 45 */

/* The arguments behind format go to tell with this level. */
#define TELL(tell, level) do { va_list rest; va_start(rest, format); tell(level, WG_APP, format, rest); va_end(rest); } while (0)

/* As tgc_vlog. */
static void tell_why(char level, const char *app, const char *format, va_list rest) {
    const int failed = errno;
    char what[TG_LIMIT_LOG_LINE - BEFORE - REASON], why[REASON];
    if (vsnprintf(what, sizeof what, format, rest) < 0) what[0] = 0;
    if (strerror_r(failed, why, sizeof why) == 0) tgc_log(level, app, "%s: %s", what, why);
    else tgc_log(level, app, "%s: %d", what, failed);         /* one that has no words */
    errno = failed;
}

void wg_log_info(const char *format, ...) { TELL(tgc_vlog, 'I'); }
void wg_log_warning(const char *format, ...) { TELL(tgc_vlog, 'W'); }
void wg_log_error(const char *format, ...) { TELL(tgc_vlog, 'E'); }
void wg_log_warning_why(const char *format, ...) { TELL(tell_why, 'W'); }
void wg_log_error_why(const char *format, ...) { TELL(tell_why, 'E'); }
