// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/shared/menu.h"

#include <sys/stat.h>

#include "tg_contract.h"
#include "tgc.h"

/* The popup's file is there while one is open; what an app leaves that crashed is emptied (tinkerglass, device/core/display/display.c, popup_ram_reclaim).
 * Its lock is not tried: an app that starts just then would not get it. */
int wg_menu_open(void) {
    char popup[TGC_PATH_MAX];
    struct stat is;
    return stat(tgc_join(popup, sizeof popup, TG_PATH_RUN, TG_FILE_POPUP), &is) == 0 && is.st_size > 0;
}
