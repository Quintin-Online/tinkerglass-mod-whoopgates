// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/shared/menu.h"

#include <string.h>

#include "tg_contract.h"
#include "tg_popup.h"
#include "tgc.h"

int wg_menu_look(wg_box *at) {
    char popup[TGC_PATH_MAX], text[sizeof(tg_popup_hdr) + 1];       /* tgc_read ends it with a 0 */
    tg_popup_hdr is;
    *at = (wg_box){ 0 };
    /* The popup's file is there while one is open; what an app leaves that crashed is emptied (tinkerglass, device/core/display/display.c, popup_ram_reclaim).
     * Its lock is not tried: an app that starts just then would not get it. */
    const long n = tgc_read(tgc_join(popup, sizeof popup, TG_PATH_RUN, TG_FILE_POPUP), text, sizeof text);
    if (n <= 0) return 0;
    if (n < (long)sizeof is) return 1;
    memcpy(&is, text, sizeof is);
    if (is.magic == TG_POPUP_MAGIC) *at = (wg_box){ is.x, is.y, is.x + is.w, is.y + is.h };
    return 1;
}

int wg_menu_open(void) {
    wg_box at;
    return wg_menu_look(&at);
}
