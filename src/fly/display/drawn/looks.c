// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/looks.h"

#include "draw/box.h"
#include "draw/text.h"
#include "text/write.h"

/* How it looks. Pixels; a line is what a text stands on, from the box's top */
#define STYLE WG_SLANTED
#define WIDE WG_LOOK_WIDE
#define ROUND 10
#define BOX_RGB 0x262c3c
#define BOX_ALPHA 0.8
#define BAR_HIGH 3              /* the bright line on top */
#define BAR_RGB 0xcef046
#define LABEL_RGB 0xa5aab6
#define INDENT 16               /* of a text, from the box's side */
#define ROW_INDENT 10

#define HEAD_HIGH 20
#define HEAD_LINE 36
#define LAP_BOX 44              /* the box with nothing more in it */
#define TIME_HIGH 48
#define TIME_LINE 106
#define NEXT_HIGH 17
#define GATE_HIGH 22
#define NEXT_LINE 156
#define TIME_BOX 126            /* without a next gate */
#define FULL_BOX WG_LOOK_HIGH

#define ROW_LABEL 14
#define ROW_VALUE 22
#define ROW_LINE 48             /* the first row's */
#define ROW 50                  /* to the next one */
#define ROWS_BOX 26             /* a box with no rows */

#define TOTAL_LINE 78           /* of a race flown before */
#define BEST_LINE 118

#define NEWS_LETTERS 24

#define GAP 12                  /* between a label and its value */
#define END (WIDE - ROW_INDENT) /* where a text ends at the latest */

static const uint32_t value_rgb[] = { [WG_PLAIN] = WG_WHITE, [WG_GOOD] = WG_GREEN, [WG_BAD] = 0xff3c3c, [WG_LOW] = 0xffb020 };

/* A box, and the canvas it is on. */
typedef struct { int x, y; const wg_canvas *c; } frame;

static frame open_box(const wg_canvas *c, int y, int high) {
    wg_box_fill(c, (wg_box){ 0, y, WIDE, y + high }, ROUND, BOX_RGB, BOX_ALPHA);
    wg_box_fill(c, (wg_box){ ROUND, y, WIDE - ROUND, y + BAR_HIGH }, 0, BAR_RGB, 1);
    return (frame){ 0, y, c };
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

static void draw_next(const frame *f, const wg_told *next, int line) {
    char gate[24];
    wg_write(gate, sizeof gate, "GATE %s", next->value);
    const int bad = next->tone == WG_BAD, x = GAP + put(f, next->label, INDENT, line, NEXT_HIGH, bad ? value_rgb[WG_BAD] : LABEL_RGB);
    if (next->value[0]) put(f, gate, x, line, fit(gate, GATE_HIGH, END - x), bad ? value_rgb[WG_BAD] : BAR_RGB);
}

/* What a box is about. */
static void draw_head(const frame *f, const wg_told *t, uint32_t rgb) {
    char text[32];
    wg_write(text, sizeof text, "%s %s", t->label, t->value);
    put(f, text, INDENT, HEAD_LINE, fit(text, HEAD_HIGH, WIDE - INDENT), rgb);
}

static int lap_box(const wg_told *time, const wg_told *next) {
    if (next->label[0]) return FULL_BOX;
    return time->label[0] ? TIME_BOX : LAP_BOX;
}

void wg_look_lap(const wg_board *b, const wg_canvas *c) {
    const wg_told *lap = &b->item[WG_LAP], *time = &b->item[WG_TIME], *next = &b->item[WG_NEXT];
    if (!lap->label[0]) return;
    const int more = time->label[0] || next->label[0];
    const frame f = open_box(c, 0, lap_box(time, next));
    draw_head(&f, lap, more ? LABEL_RGB : WG_WHITE);
    if (next->label[0]) draw_next(&f, next, NEXT_LINE);
}

static void draw_row(const frame *f, const wg_told *t, int line) {
    const int from = GAP + put(f, t->label, ROW_INDENT, line, ROW_LABEL, LABEL_RGB), high = fit(t->value, ROW_VALUE, END - from);
    put(f, t->value, END - wg_text_width(t->value, high, STYLE), line, high, value_rgb[t->tone]);
}

void wg_look_times(const wg_board *b, const wg_canvas *c) {
    int rows = 0;
    while (rows < WG_ITEMS - WG_LAST && b->item[WG_LAST + rows].label[0]) rows++;
    if (!rows) return;
    const frame f = open_box(c, 0, ROWS_BOX + ROW * rows);
    for (int i = 0; i < rows; i++) draw_row(&f, &b->item[WG_LAST + i], ROW_LINE + ROW * i);
}

void wg_look_time(const wg_board *b, const wg_canvas *c, int x, int y) {
    const wg_told *time = &b->item[WG_TIME];
    if (time->label[0]) put(&(frame){ x, y, c }, time->value, INDENT, TIME_LINE, fit(time->value, TIME_HIGH, END - INDENT), value_rgb[time->tone]);
}

void wg_look_news(const wg_board *b, const wg_canvas *c) {
    const wg_told *news = &b->news;
    if (!news->label[0]) return;
    const frame f = open_box(c, 0, WG_LOOK_STRIP_HIGH);
    const int high = fit(news->label, NEWS_LETTERS, WIDE - 2 * ROW_INDENT);
    put(&f, news->label, (WIDE - wg_text_width(news->label, high, STYLE)) / 2, (WG_LOOK_STRIP_HIGH + high) / 2, high, value_rgb[news->tone]);
}

/* Each of these: where the next box below it begins. */
static int draw_then(const wg_told *then, const wg_canvas *c, int y) {
    const frame f = open_box(c, y, WG_LOOK_STRIP_HIGH);
    draw_next(&f, then, (WG_LOOK_STRIP_HIGH + GATE_HIGH) / 2);
    return y + WG_LOOK_STRIP_HIGH + WG_LOOK_APART;
}

static int draw_race(const wg_raced *r, const wg_canvas *c, int y) {
    const frame f = open_box(c, y, WG_LOOK_RACE_HIGH(r->rows));
    draw_head(&f, &r->race, LABEL_RGB);
    draw_row(&f, &r->total, TOTAL_LINE);
    draw_row(&f, &r->best, BEST_LINE);
    return y + WG_LOOK_RACE_HIGH(r->rows) + WG_LOOK_APART;
}

void wg_look_races(const wg_board *b, int all, const wg_canvas *c) {
    int n = 0;
    while (n < WG_RACED && b->raced[n].race.label[0]) n++;
    int y = b->then.label[0] ? draw_then(&b->then, c, 0) : 0;
    for (int i = all || !n ? 0 : n - 1; i < n; i++) y = draw_race(&b->raced[i], c, y);
}
