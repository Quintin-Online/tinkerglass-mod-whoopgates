// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/switch.h"

#include <string.h>
#include <unistd.h>

#include "text/write.h"
#include "tg_status.h"
#include "tgc.h"

#define TEXT 256

/* "boot=" and what the kernel calls the time since the goggles started: random(4), boot_id. Empty: not known. */
static void boot(char *out, size_t n) {
    char path[TGC_PATH_MAX], id[64];
    out[0] = 0;
    if (tgc_read(tgc_path(path, sizeof path, "/proc/sys/kernel/random/boot_id"), id, sizeof id) > 0) wg_write(out, n, "boot=%s", id);
}

pid_t wg_switch_running(const char *file) {
    char text[TEXT];
    tg_status s;
    if (tg_status_read(file, text, sizeof text) < 0) return 0;
    tg_status_parse(text, &s);
    return s.pid > 1 && s.pid != getpid() && tg_status_writer_alive(&s) ? (pid_t)s.pid : 0;
}

int wg_switch_killed(const char *file) {
    char text[TEXT], now[80];
    if (tg_status_read(file, text, sizeof text) < 0 || wg_switch_running(file)) return 0;
    boot(now, sizeof now);
    return now[0] && strstr(text, now);
}

int wg_switch_on(const char *file) {
    char text[TEXT];
    const int n = tg_status_self(text, sizeof text);
    boot(text + n, sizeof text - (size_t)n);
    return tg_status_store(file, text);
}
