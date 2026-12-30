// SPDX-License-Identifier: AGPL-3.0-or-later
#include "store/numbers_file.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "text/number.h"
#include "text/write.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

#define LARGEST 999999999
#define NUMBER_TEXT 12          /* a number and a blank */

static int read_all(const char *at, int out[], int most) {
    int n = 0;
    while (*(at += strspn(at, " \n"))) {
        long long number;
        if (n == most || wg_number(&at, 0, LARGEST, &number) < 0) return -1;
        out[n++] = (int)number;
    }
    return n ? n : -1;
}

int wg_store_load(const char *folder, const char *name, int out[], int most) {
    char file[TGC_PATH_MAX], text[TG_GATE_MAX * NUMBER_TEXT + 1];
    const long n = tgc_read(tgc_join(file, sizeof file, folder, name), text, sizeof text);
    if (n < 0) return errno == ENOENT ? 0 : -1;
    return strlen(text) == (size_t)n && n < (long)sizeof text - 1 ? read_all(text, out, most) : -1;         /* else it is more than was ever saved, or no text */
}

int wg_store_save(const char *folder, const char *name, const int numbers[], int n) {
    char file[TGC_PATH_MAX], text[TG_GATE_MAX * NUMBER_TEXT] = "";
    int at = 0;
    for (int i = 0; i < n; i++) at += snprintf(text + at, sizeof text - (size_t)at, i ? " %d" : "%d", numbers[i]);
    wg_write(text + at, sizeof text - (size_t)at, "\n");
    return tgc_write_str(tgc_join(file, sizeof file, folder, name), text);
}
