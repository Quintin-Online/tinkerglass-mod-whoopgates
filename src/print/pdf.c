// SPDX-License-Identifier: AGPL-3.0-or-later
#include "print/pdf.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "text/write.h"

/* Objects 1 to 3 are the catalog, the page tree and the font; each page is one followed by its content. */
#define FIRST_PAGE 4
#define LENGTH_DIGITS 10

static double pt(double mm) { return mm * 72 / 25.4; }

static void put(wg_pdf *p, const char *format, ...) __attribute__((format(printf, 2, 3)));
static void put(wg_pdf *p, const char *format, ...) {
    while (!p->failed) {
        va_list ap;
        va_start(ap, format);
        int n = vsnprintf(p->buf + p->n, p->cap - p->n, format, ap);
        va_end(ap);
        if (n >= 0 && (size_t)n < p->cap - p->n) {
            p->n += (size_t)n;
            return;
        }
        char *more = n < 0 ? NULL : realloc(p->buf, p->cap * 2 + (size_t)n);
        if (!more) {
            p->failed = 1;
            return;
        }
        p->buf = more;
        p->cap = p->cap * 2 + (size_t)n;
    }
}

static void object(wg_pdf *p) {
    if (p->failed) return;
    p->at[p->objects++] = p->n;
    put(p, "%d 0 obj\n", p->objects);
}

void wg_pdf_begin(wg_pdf *p, int pages) {
    *p = (wg_pdf){ .pages = pages, .cap = 4096 };
    p->buf = malloc(p->cap);
    p->at = malloc(sizeof *p->at * (size_t)(FIRST_PAGE - 1 + 2 * pages));
    p->failed = !p->buf || !p->at;
    put(p, "%%PDF-1.4\n");
    object(p);
    put(p, "<< /Type /Catalog /Pages 2 0 R >>\nendobj\n");
    object(p);
    put(p, "<< /Type /Pages /Count %d /Kids [", pages);
    for (int i = 0; i < pages; i++) put(p, "%s%d 0 R", i ? " " : "", FIRST_PAGE + 2 * i);
    put(p, "] >>\nendobj\n");
    object(p);
    put(p, "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>\nendobj\n");
}

static void fill(wg_pdf *p) {
    if (p->boxes) put(p, "f\n");
    p->boxes = 0;
}

static void end_page(wg_pdf *p) {
    if (p->height <= 0) return;
    fill(p);
    p->height = 0;
    if (p->failed) return;
    char digits[LENGTH_DIGITS + 1];
    wg_write(digits, sizeof digits, "%0*u", LENGTH_DIGITS, (unsigned)(p->n - p->stream_at - 1));   /* its last line's end is not its own */
    memcpy(p->buf + p->length_at, digits, LENGTH_DIGITS);
    put(p, "endstream\nendobj\n");
}

void wg_pdf_page(wg_pdf *p, double width, double height) {
    end_page(p);
    object(p);
    put(p, "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 %.3f %.3f] /Resources << /Font << /F1 3 0 R >> >> /Contents %d 0 R >>\nendobj\n",
        pt(width), pt(height), p->objects + 1);
    object(p);
    put(p, "<< /Length ");
    p->length_at = p->n;
    put(p, "%0*d >>\nstream\n", LENGTH_DIGITS, 0);
    p->stream_at = p->n;
    p->height = height;
}

void wg_pdf_box(wg_pdf *p, double x, double y, double w, double h) {
    put(p, "%.3f %.3f %.3f %.3f re\n", pt(x), pt(p->height - y - h), pt(w), pt(h));
    p->boxes++;
}

void wg_pdf_text(wg_pdf *p, double x, double y, double size, const char *text) {
    fill(p);
    put(p, "BT /F1 %.3f Tf %.3f %.3f Td (%s) Tj ET\n", pt(size), pt(x), pt(p->height - y), text);
}

char *wg_pdf_end(wg_pdf *p, size_t *n) {
    end_page(p);
    size_t table = p->n;
    put(p, "xref\n0 %d\n0000000000 65535 f \n", p->objects + 1);
    for (int i = 0; i < p->objects; i++) put(p, "%010zu 00000 n \n", p->at[i]);
    put(p, "trailer\n<< /Size %d /Root 1 0 R >>\nstartxref\n%zu\n%%%%EOF\n", p->objects + 1, table);
    free(p->at);
    p->at = NULL;
    if (p->failed) {
        free(p->buf);
        p->buf = NULL;
    }
    *n = p->n;
    return p->buf;
}
