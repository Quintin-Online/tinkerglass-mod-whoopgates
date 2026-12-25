// SPDX-License-Identifier: AGPL-3.0-or-later
#include "course/course.h"

#include <stdlib.h>
#include <string.h>

static const char *const shapes[] = TG_GATE_SHAPES, *const sizes[] = TG_GATE_SIZES, *const colours[] = TG_GATE_COLOURS,
                  *const sides[] = TG_GATE_SIDES;
const wg_list wg_lists[WG_PICKS] = {
    [WG_SHAPE] = { "Shape", shapes, TG_GATE_SHAPES_COUNT },
    [WG_SIZE] = { "Size", sizes, TG_GATE_SIZES_COUNT },
    [WG_COLOUR] = { "Colour", colours, TG_GATE_COLOURS_COUNT },
    [WG_SIDE] = { "Side of the AprilTag", sides, TG_GATE_SIDES_COUNT },
};

void wg_course_fill(wg_course *c) {
    static const int first[WG_PICKS] = { WG_COLOUR, WG_SHAPE, WG_SIZE, WG_SIDE };
    for (int i = 0; i < TG_GATE_MAX; i++)
        for (int p = 0, look = i; p < WG_PICKS; look /= wg_lists[first[p++]].n) c->gate[i].pick[first[p]] = look % wg_lists[first[p]].n;
}

uint32_t wg_gate_rgb(const wg_gate *g) {
    static const char *const rgb[] = TG_GATE_RGB;
    return (uint32_t)strtoul(rgb[g->pick[WG_COLOUR]], NULL, 16);
}

int wg_course_alike(const wg_course *c, int i) {
    int n = 0;
    for (int k = 0; k < i; k++) n += !memcmp(&c->gate[k], &c->gate[i], sizeof c->gate[i]);
    return n;
}

int wg_course_marker(const wg_course *c, int i) {
    int look = 0;
    for (int p = 0; p < WG_PICKS; p++) look = look * wg_lists[p].n + c->gate[i].pick[p];
    return 1 + look * TG_GATE_ALIKE + wg_course_alike(c, i) % TG_GATE_ALIKE;
}

int wg_gate_of(int marker, wg_gate *out) {
    if (marker < 1 || marker > TG_GATE_MAX) return -1;
    int look = (marker - 1) / TG_GATE_ALIKE;
    for (int p = WG_PICKS - 1; p >= 0; look /= wg_lists[p--].n) out->pick[p] = look % wg_lists[p].n;
    return 0;
}
