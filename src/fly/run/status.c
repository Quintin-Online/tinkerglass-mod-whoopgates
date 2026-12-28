// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/status.h"

#include <stdio.h>
#include <string.h>

#include "app.h"
#include "tg_status.h"
#include "tgc.h"

/* Whether a text is another than the last one, which it is from now on. */
static int is_new(char last[TG_STATUS_TEXT], const char *text) {
    if (!strcmp(last, text)) return 0;
    snprintf(last, TG_STATUS_TEXT, "%s", text);
    return 1;
}

void wg_status_say(const char *file, const char *tone, const char *value, const char *detail, int ended) {
    static char last_value[TG_STATUS_TEXT], last_detail[TG_STATUS_TEXT];
    char text[512];
    const int new_value = is_new(last_value, value), new_detail = is_new(last_detail, detail);
    if (!new_value && !new_detail) return;      /* the folder is on flash: only what is new */
    if (new_value && !ended) tgc_log('I', WG_APP, "Show gates: %s", value);
    const int n = ended ? 0 : tg_status_self(text, sizeof text);
    snprintf(text + n, sizeof text - (size_t)n, "tone=%s\nvalue=%s\ndetail=%s\nshort=%s\n", tone, value, detail, value);
    tg_status_store(file, text);
}
