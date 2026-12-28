/*
 * letter.h — a character over the video.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LETTER_H
#define WHOOPGATES_LETTER_H

#include "draw/glyph.h"
#include "draw/canvas.h"

/* x: its middle, bottom: the line it stands on, high: its height without the edge, pixels; alpha: 0 to 1; style: glyph.h; rgb: what is white in the glyph. One without a glyph leaves the canvas as it is. */
typedef struct { double x, bottom, alpha; int high, style; uint32_t rgb; } wg_letter;

#define WG_WHITE 0xffffff
#define WG_GREEN 0x46eb64

void wg_letter_draw(const wg_canvas *c, wg_box within, char what, const wg_letter *l);

#endif
