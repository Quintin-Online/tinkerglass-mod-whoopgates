// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/shared/notice.h"

#include <unistd.h>

#include "app.h"
#include "log/log.h"
#include "tg_contract.h"
#include "tg_ui.h"
#include "tgc.h"

#define LOOK_MS 100
#define QUIET_MS 2000           /* no popup for so long: the console starts an app only after its own popup has gone (docs/architecture.md) */

int wg_notice_wait(const volatile sig_atomic_t *end) {
    char popup[TGC_PATH_MAX];           /* there while one is open. Its lock is not tried: an app that starts just then would not get it */
    tgc_join(popup, sizeof popup, TG_PATH_RUN, TG_FILE_POPUP);
    for (int quiet = 0; quiet < QUIET_MS; quiet += LOOK_MS) {
        if (*end) return -1;
        if (access(popup, F_OK) == 0) quiet = 0;
        tgc_sleep_ms(LOOK_MS);
    }
    return 0;
}

void wg_notice_show(const char *title, const char *text) {
    tg_ui *ui = tg_ui_open_popup_at(WG_APP, 0, 0, TG_UI_W, TG_UI_H);
    if (!ui) {
        wg_log_warning("cannot show the message: %s", title);
        return;
    }
    tg_ui_key_sounds(ui);
    tg_ui_detail(ui, title, text, 1);
    tg_ui_close(ui);
}
