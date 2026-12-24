/*
 * pdf.h — writes a PDF file (ISO 32000-1) into memory: pages of black boxes and lines of text.
 * Places are millimetres from the page's top left corner, y downwards.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PDF_H
#define WHOOPGATES_PDF_H

#include <stddef.h>

typedef struct {
    char *buf;
    size_t n, cap;
    size_t *at;                 /* where each object begins */
    int objects, pages;
    double height;              /* the page being written, mm; 0: none */
    size_t length_at, stream_at;
    int boxes;                  /* boxes not filled yet */
    int failed;                 /* no memory: everything after it does nothing */
} wg_pdf;

void wg_pdf_begin(wg_pdf *p, int pages);
void wg_pdf_page(wg_pdf *p, double width, double height);
/* Boxes in a row are filled together, so that touching ones have no hairline between them. */
void wg_pdf_box(wg_pdf *p, double x, double y, double w, double h);
/* text: printable ASCII without brackets and backslashes, which PDF would read as its own; y: its baseline */
void wg_pdf_text(wg_pdf *p, double x, double y, double size, const char *text);
/* The file, for the caller to free, and its length; NULL when there was not enough memory. */
char *wg_pdf_end(wg_pdf *p, size_t *n);

#endif
