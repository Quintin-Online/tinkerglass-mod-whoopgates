// SPDX-License-Identifier: AGPL-3.0-or-later
#include "print/save.h"

#include <stdlib.h>

#include "print/card.h"
#include "print/sheet.h"
#include "text/write.h"
#include "tgc.h"

int wg_sheets_save(const wg_course *c, int paper, char name[WG_SHEETS_NAME]) {
    char card[TGC_PATH_MAX];
    size_t n;
    char *bytes = wg_sheets(c, paper, &n);
    wg_write(name, WG_SHEETS_NAME, "gates-%s.pdf", wg_papers[paper]);
    if (!bytes) return WG_CARD_NO_MEMORY;
    const int did = wg_card_save(tgc_path(card, sizeof card, TG_CARD_PATH), name, bytes, n);
    free(bytes);
    return did;
}
