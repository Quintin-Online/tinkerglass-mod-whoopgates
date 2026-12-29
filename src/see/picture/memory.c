// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/picture/memory.h"

#include <stdlib.h>
#include <string.h>

#define NAME " : System RAM"

static int is_memory(const char *name) { return !strncmp(name, NAME, strlen(NAME)) && (name[strlen(NAME)] == '\n' || !name[strlen(NAME)]); }

/* The addresses of a line that is about memory, "from-to : System RAM". 0: it is not */
static int range_of(const char *line, uint64_t *from, uint64_t *to) {
    char *end;
    *from = strtoull(line, &end, 16);
    if (end == line || *end != '-') return 0;
    const char *second = end + 1;
    *to = strtoull(second, &end, 16);
    return end != second && *to > *from && is_memory(end);
}

void wg_memory_parse(const char *iomem, wg_memory *out) {
    *out = (wg_memory){ 0 };
    for (const char *line = iomem; line && out->n < WG_MEMORY_PARTS; line = strchr(line, '\n')) {
        line += *line == '\n';
        out->n += range_of(line, &out->part[out->n].from, &out->part[out->n].to);
    }
}

int wg_memory_holds(const wg_memory *m, uint64_t from, uint64_t size) {
    for (int i = 0; i < m->n && size; i++)
        if (from >= m->part[i].from && from <= m->part[i].to && size - 1 <= m->part[i].to - from) return 1;
    return 0;
}
