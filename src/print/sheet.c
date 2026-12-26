// SPDX-License-Identifier: AGPL-3.0-or-later
#include "print/sheet.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "print/pdf.h"
#include "print/tag.h"

const char *const wg_papers[TG_PAPER_NAMES_COUNT] = TG_PAPER_NAMES;

typedef struct { wg_pdf pdf; double width, height; } sheets;

/* The marker with its black square's top left corner at x, y and that square's side. */
static void tag(sheets *s, int marker, double x, double y, double side) {
    const double cell = side / WG_TAG_CELLS;
    for (int r = 0; r < WG_TAG_CELLS; r++)
        for (int from = 0, to; from < WG_TAG_CELLS; from = to) {
            for (to = from + 1; to < WG_TAG_CELLS && wg_tag_black(marker, r, to) == wg_tag_black(marker, r, from); to++) {}
            if (wg_tag_black(marker, r, from)) wg_pdf_box(&s->pdf, x + from * cell, y + r * cell, (to - from) * cell, cell);
        }
}

/* A new page with the line that shows whether the printer kept the size. */
static void page(sheets *s) {
    double left = (s->width - 100) / 2;
    wg_pdf_page(&s->pdf, s->width, s->height);
    wg_pdf_box(&s->pdf, left, s->height - 18, 100, 0.5);
    wg_pdf_text(&s->pdf, left, s->height - 12, 4, "This line is 100 mm long. If not, print again at 100 % size.");
}

static void gate_page(sheets *s, const wg_course *c, int i) {
    double left = (s->width - TG_GATE_MARKER_MM) / 2;
    const char *word[WG_PICKS];
    char line[64], loud[16] = "";
    for (int p = 0; p < WG_PICKS; p++) word[p] = wg_lists[p].words[c->gate[i].pick[p]];
    for (int k = 0; word[WG_SIDE][k] && k < (int)sizeof loud - 1; k++) loud[k] = (char)toupper((unsigned char)word[WG_SIDE][k]);
    page(s);
    snprintf(line, sizeof line, "Gate %d", i + 1);
    wg_pdf_text(&s->pdf, left, 30, 18, line);
    snprintf(line, sizeof line, "%s, %s, %s", word[WG_SHAPE], word[WG_SIZE], word[WG_COLOUR]);
    wg_pdf_text(&s->pdf, left, 40, 6, line);
    wg_pdf_text(&s->pdf, left, 48, 5, "Put this up flat and upright, facing the drone.");
    const int beside = !strcmp(word[WG_SIDE], "left") || !strcmp(word[WG_SIDE], "right");
    snprintf(line, sizeof line, "The gate appears %s%s%s this sheet.", beside ? "to the " : "", loud, beside ? " of" : "");
    wg_pdf_text(&s->pdf, left, 56, 5, line);
    tag(s, wg_course_marker(c, i), left, TG_GATE_MARKER_TOP_MM, TG_GATE_MARKER_MM);
}

static void calibration_page(sheets *s) {
    double left = (s->width - (TG_CALIBRATION_COLUMNS - 1) * TG_CALIBRATION_PITCH_MM - TG_CALIBRATION_MARKER_MM) / 2;
    page(s);
    wg_pdf_text(&s->pdf, left, 20, 8, "Whoop Gates: lens calibration");
    for (int i = 0; i < TG_CALIBRATION_COLUMNS * TG_CALIBRATION_ROWS; i++)
        tag(s, TG_CALIBRATION_FIRST + i, left + i % TG_CALIBRATION_COLUMNS * TG_CALIBRATION_PITCH_MM,
            34 + i / TG_CALIBRATION_COLUMNS * TG_CALIBRATION_PITCH_MM, TG_CALIBRATION_MARKER_MM);
}

char *wg_sheets(const wg_course *c, int paper, size_t *n) {
    static const double widths[] = TG_PAPER_WIDTH_MM, heights[] = TG_PAPER_HEIGHT_MM;
    sheets s = { .width = widths[paper], .height = heights[paper] };
    wg_pdf_begin(&s.pdf, c->n + 1);
    for (int i = 0; i < c->n; i++) gate_page(&s, c, i);
    calibration_page(&s);
    return wg_pdf_end(&s.pdf, n);
}
