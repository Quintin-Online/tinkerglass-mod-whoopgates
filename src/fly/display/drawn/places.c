// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/places.h"

#include <stdio.h>

#include "draw/box.h"
#include "draw/text.h"

/* How it looks. Pixels; a line is what a text stands on, from the box's top */
#define STYLE WG_SLANTED
#define ASIDE 10                /* from the panel's side */
#define TOP 30
#define WIDE 220
#define ROUND 10
#define BOX_RGB 0x262c3c
#define BOX_ALPHA 0.8
#define BAR_HIGH 3              /* the bright line on top */
#define BAR_RGB 0xcef046
#define LABEL_RGB 0xa5aab6
#define INDENT 16               /* of a text, from the box's side */
#define ROW_INDENT 10

#define LAP_HIGH 20
#define LAP_LINE 36
#define LAP_BOX 44              /* the box with nothing more in it */
#define TIME_HIGH 48
#define TIME_LINE 106
#define NEXT_HIGH 17
#define GATE_HIGH 22
#define NEXT_LINE 156
#define TIME_BOX 126            /* without a next gate */
#define FULL_BOX 176

#define ROW_LABEL 14
#define ROW_VALUE 22
#define ROW_LINE 48             /* the first row's */
#define ROW 50                  /* to the next one */
#define ROWS_BOX 26             /* a box with no rows */

#define GAP 12                  /* between a label and its value */
#define END (WIDE - ROW_INDENT) /* where a text ends at the latest */

static const uint32_t value_rgb[] = { [WG_PLAIN] = WG_WHITE, [WG_GOOD] = 0x46eb64, [WG_BAD] = 0xff3c3c };

/* A box, and the canvas it is on. */
typedef struct { int x, y; const wg_canvas *c; } frame;

static frame open_box(const wg_canvas *c, int x, int high) {
    wg_box_fill(c, (wg_box){ x, TOP, x + WIDE, TOP + high }, ROUND, BOX_RGB, BOX_ALPHA);
    wg_box_fill(c, (wg_box){ x + ROUND, TOP, x + WIDE - ROUND, TOP + BAR_HIGH }, 0, BAR_RGB, 1);
    return (frame){ x, TOP, c };
}

/* The height at which a text has room, at most that. */
static int fit(const char *text, int high, int room) {
    while (high > 1 && wg_text_width(text, high, STYLE) > room) high--;
    return high;
}

/* Where it ends. */
static int put(const frame *f, const char *text, int x, int line, int high, uint32_t rgb) {
    wg_text_draw(f->c, (wg_box){ 0, 0, f->c->w, f->c->h }, text, (wg_letter){ f->x + x, f->y + line, 1, high, STYLE, rgb });
    return x + wg_text_width(text, high, STYLE);
}

static void draw_next(const frame *f, const wg_told *next) {
    char gate[24];
    snprintf(gate, sizeof gate, "GATE %s", next->value);
    const int bad = next->tone == WG_BAD, x = GAP + put(f, next->label, INDENT, NEXT_LINE, NEXT_HIGH, bad ? value_rgb[WG_BAD] : LABEL_RGB);
    if (next->value[0]) put(f, gate, x, NEXT_LINE, fit(gate, GATE_HIGH, END - x), bad ? value_rgb[WG_BAD] : BAR_RGB);
}

static int lap_box(const wg_told *time, const wg_told *next) {
    if (next->label[0]) return FULL_BOX;
    return time->label[0] ? TIME_BOX : LAP_BOX;
}

static void draw_lap(const wg_board *b, const wg_canvas *c) {
    const wg_told *lap = &b->item[WG_LAP], *time = &b->item[WG_TIME], *next = &b->item[WG_NEXT];
    if (!lap->label[0]) return;
    const int more = time->label[0] || next->label[0];
    const frame f = open_box(c, ASIDE, lap_box(time, next));
    char text[32];
    snprintf(text, sizeof text, "%s %s", lap->label, lap->value);
    put(&f, text, INDENT, LAP_LINE, LAP_HIGH, more ? LABEL_RGB : WG_WHITE);
    if (time->label[0]) put(&f, time->value, INDENT, TIME_LINE, fit(time->value, TIME_HIGH, END - INDENT), WG_WHITE);
    if (next->label[0]) draw_next(&f, next);
}

static void draw_row(const frame *f, const wg_told *t, int line) {
    const int from = GAP + put(f, t->label, ROW_INDENT, line, ROW_LABEL, LABEL_RGB), high = fit(t->value, ROW_VALUE, END - from);
    put(f, t->value, END - wg_text_width(t->value, high, STYLE), line, high, value_rgb[t->tone]);
}

static void draw_times(const wg_board *b, const wg_canvas *c) {
    int rows = 0;
    while (rows < WG_ITEMS - WG_LAST && b->item[WG_LAST + rows].label[0]) rows++;
    if (!rows) return;
    const frame f = open_box(c, c->w - ASIDE - WIDE, ROWS_BOX + ROW * rows);
    for (int i = 0; i < rows; i++) draw_row(&f, &b->item[WG_LAST + i], ROW_LINE + ROW * i);
}

void wg_places_draw(const wg_board *b, const wg_canvas *c) {
    draw_lap(b, c);
    draw_times(b, c);
}
