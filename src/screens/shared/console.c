// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/shared/console.h"

#include <errno.h>
#include <string.h>

#include "app.h"
#include "log/log.h"
#include "tg_contract.h"
#include "tg_request.h"
#include "tgc.h"

/* The line of a launch request: a mod's ID (contract/device.json, files.$launch) */
#define CONSOLE "core.settings\n"

void wg_console_open(void) {
    char prefix[TGC_PATH_MAX], path[TG_REQUEST_PATH];
    tgc_join(prefix, sizeof prefix, TG_PATH_RUN, TG_FILE_LAUNCH);
    if (tg_request_put(prefix, WG_APP, CONSOLE, strlen(CONSOLE), path, sizeof path) != 0)
        wg_log_warning("cannot open the console again: %s", strerror(errno));
}
