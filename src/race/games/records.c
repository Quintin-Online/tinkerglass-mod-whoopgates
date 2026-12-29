// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/records.h"

#include "store/numbers_file.h"
#include "tg_whoopgates_contract.h"

int wg_records_load(const char *folder, wg_records *out) {
    *out = (wg_records){ 0 };
    const int n = wg_store_load(folder, TG_STORE_RECORDS, out->gates, WG_GAMES);
    if (n < 0) *out = (wg_records){ 0 };
    return n < 0 ? -1 : n > 0;
}

int wg_records_save(const char *folder, const wg_records *r) { return wg_store_save(folder, TG_STORE_RECORDS, r->gates, WG_GAMES); }
