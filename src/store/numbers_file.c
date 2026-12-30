// SPDX-License-Identifier: AGPL-3.0-or-later
#include "store/numbers_file.h"

#include <errno.h>
#include <stdio.h>

#include "text/write.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

#define NUMBER_TEXT 12          /* a number and a blank */

static int read_all(FILE *f, int out[], int most) {
    char more[2];               /* a digit too many */
    int n = 0;
    for (int number, got; (got = fscanf(f, "%9d%1[0-9]", &number, more)) != EOF;) {
        if (got != 1 || number < 0 || n == most) return -1;
        out[n++] = number;
    }
    return n ? n : -1;
}

int wg_store_load(const char *folder, const char *name, int out[], int most) {
    char file[TGC_PATH_MAX];
    FILE *f = fopen(tgc_join(file, sizeof file, folder, name), "re");
    if (!f) return errno == ENOENT ? 0 : -1;
    const int n = read_all(f, out, most);
    fclose(f);
    return n;
}

int wg_store_save(const char *folder, const char *name, const int numbers[], int n) {
    char file[TGC_PATH_MAX], text[TG_GATE_MAX * NUMBER_TEXT] = "";
    int at = 0;
    for (int i = 0; i < n; i++) at += snprintf(text + at, sizeof text - (size_t)at, i ? " %d" : "%d", numbers[i]);
    wg_write(text + at, sizeof text - (size_t)at, "\n");
    return tgc_write_str(tgc_join(file, sizeof file, folder, name), text);
}
