// SPDX-License-Identifier: AGPL-3.0-or-later
#include "print/card.h"

#include <errno.h>
#include <string.h>
#include <sys/stat.h>

#include "text/write.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

/* Without a card its folder may still be there, on the goggles' own storage: a card is another filesystem than
 * the folder it is mounted in. */
static int mounted(const char *card) {
    char above[TGC_PATH_MAX];
    struct stat on, under;
    wg_write(above, sizeof above, "%s", card);
    char *const last = strrchr(above, '/');
    if (!last) return 0;
    *last = 0;
    return stat(card, &on) == 0 && stat(above, &under) == 0 && on.st_dev != under.st_dev;
}

int wg_card_save(const char *card, const char *name, const char *bytes, size_t n) {
    char folder[TGC_PATH_MAX], file[TGC_PATH_MAX];
    if (!mounted(card)) return WG_CARD_NONE;
    tgc_join(folder, sizeof folder, card, TG_CARD_FOLDER);
    tgc_join(file, sizeof file, folder, name);
    if (tgc_mkdirs(folder, 0755) == 0 && tgc_write_atomic(file, bytes, n, 0644) == 0) return WG_CARD_SAVED;
    return errno == ENOSPC ? WG_CARD_FULL : WG_CARD_FAILED;
}
