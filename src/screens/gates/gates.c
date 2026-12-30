// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/gates/gates.h"

#include <ctype.h>
#include <string.h>

#include "text/write.h"

#define ALIKE "Too many alike"           /* short: beside a longer one the title has no room */

/* The list's rows: how many, the gates, generate them. */
enum { ROW_COUNT, ROW_GATES };

/* a contract word as the screen shows it: "Green" */
static void word(char *out, size_t n, int pick, int place) {
    wg_write(out, n, "%s", wg_lists[pick].words[place]);
    out[0] = (char)toupper((unsigned char)out[0]);
}

static void show_list(wg_gates *g) {
    const wg_course *c = &g->course;
    wg_write(g->title, sizeof g->title, "Design gates");
    wg_write(g->value[ROW_COUNT], sizeof g->value[0], "%d", c->n);
    g->rows[ROW_COUNT] = (tg_ui_item){ .label = "Number of gates", .value = g->value[ROW_COUNT], .kind = TG_ITEM_CHOICE };
    for (int i = 0; i < c->n; i++) {
        char w[WG_PICKS][12];
        for (int p = 0; p < WG_PICKS; p++) word(w[p], sizeof w[p], p, c->gate[i].pick[p]);
        char *looks = g->value[ROW_GATES + i];
        wg_write(g->label[i], sizeof g->label[i], "Gate %d", i + 1);
        wg_write(looks, sizeof g->value[0], "%s · %s · %s · %s", w[WG_SHAPE], w[WG_SIZE], w[WG_COLOUR], w[WG_SIDE]);
        g->rows[ROW_GATES + i] = (tg_ui_item){ .label = g->label[i], .detail = looks, .kind = TG_ITEM_SUBMENU };
    }
    g->rows[ROW_GATES + c->n] = (tg_ui_item){ .label = "Print gates", .kind = TG_ITEM_SUBMENU };
    g->n = ROW_GATES + c->n + 1;
}

static void show_gate(wg_gates *g) {
    wg_write(g->title, sizeof g->title, "Gate %d", g->open + 1);
    for (int p = 0; p < WG_PICKS; p++) {
        word(g->value[p], sizeof g->value[p], p, g->course.gate[g->open].pick[p]);
        g->rows[p] = (tg_ui_item){ .label = wg_lists[p].label, .value = g->value[p], .kind = TG_ITEM_CHOICE };
    }
    g->n = WG_PICKS;
}

static int show(wg_gates *g) {
    g->note = "";
    for (int i = 0; i < g->course.n; i++) if (wg_course_alike(&g->course, i) >= TG_GATE_ALIKE) g->note = ALIKE;
    if (g->open < 0) show_list(g);
    else show_gate(g);
    return WG_CHANGED;
}

void wg_gates_begin(wg_gates *g) {
    memset(g, 0, sizeof *g);
    wg_course_fill(&g->course);
    g->course.n = 1;
    g->open = -1;
    show(g);
}

static int select_row(wg_gates *g, int row) {
    if (row < 0 || row >= g->n) return WG_NOTHING;
    g->sel = row;
    return WG_CHANGED;
}

static int go_to(wg_gates *g, int open, int sel) {
    g->open = open;
    g->sel = sel;
    return show(g);
}

/* step: 1 for Right, -1 for Left */
static int list_key(wg_gates *g, int key, int step) {
    int gate = g->sel - ROW_GATES;
    if (key == TG_UI_BACK) return WG_BACK;
    if (g->sel == ROW_COUNT) {
        int n = g->course.n + step;
        if (!step || n < 1 || n > TG_GATE_MAX) return WG_NOTHING;
        g->course.n = n;            /* the gates past n stay as they are, for when they are wanted back */
        return show(g);
    }
    if (key != TG_UI_OK) return WG_NOTHING;
    return gate < g->course.n ? go_to(g, gate, 0) : WG_GENERATE;
}

static int gate_key(wg_gates *g, int key, int step) {
    if (key == TG_UI_BACK) return go_to(g, -1, ROW_GATES + g->open);
    if (key == TG_UI_OK) step = 1;
    if (!step) return WG_NOTHING;
    int *place = &g->course.gate[g->open].pick[g->sel], n = wg_lists[g->sel].n;
    *place = (*place + step + n) % n;
    return show(g);
}

int wg_gates_key(wg_gates *g, int key) {
    if (key == TG_UI_EXIT) return WG_CLOSE;
    if (key == TG_UI_UP) return select_row(g, g->sel - 1);
    if (key == TG_UI_DOWN) return select_row(g, g->sel + 1);
    int step = (key == TG_UI_RIGHT) - (key == TG_UI_LEFT);
    return g->open < 0 ? list_key(g, key, step) : gate_key(g, key, step);
}
