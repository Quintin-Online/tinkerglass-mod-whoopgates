// SPDX-License-Identifier: AGPL-3.0-or-later
#include "print/request.h"

#include <stdlib.h>
#include <string.h>

#include "print/sheet.h"

/* What comes after the paper's name and a space, or NULL. */
static const char *read_paper(const char *at, int *paper) {
    for (*paper = 0; *paper < TG_PAPER_NAMES_COUNT; ++*paper) {
        const size_t n = strlen(wg_papers[*paper]);
        if (!strncmp(at, wg_papers[*paper], n) && at[n] == ' ') return at + n + 1;
    }
    return NULL;
}

/* What comes after a gate, or NULL. */
static const char *read_gate(const char *at, wg_gate *g) {
    for (int p = 0; p < WG_PICKS; p++) {
        char *end;
        const long place = strtol(at, &end, 10);
        if (end == at || place < 0 || place >= wg_lists[p].n) return NULL;
        g->pick[p] = (int)place;
        at = end;
    }
    return *at == ';' ? at + 1 : NULL;
}

int wg_request_read(const char *text, wg_course *c, int *paper) {
    const char *at = read_paper(text, paper);
    for (c->n = 0; at && *at; c->n++) at = c->n < TG_GATE_MAX ? read_gate(at, &c->gate[c->n]) : NULL;
    return at && c->n ? 0 : -1;
}
