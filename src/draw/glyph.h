/*
 * glyph.h — the drawing of a character at a size, made once and kept.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_GLYPH_H
#define WHOOPGATES_GLYPH_H

#include <stdint.h>

#define WG_GLYPH_H 128
#define WG_GLYPH_W 112          /* the width of the highest one that fits, and more */

/* A pixel's alpha and grey: white with a dark edge. from, to: each row's pixels that are not empty; w, h: those in use, foot: of these below the line it stands on */
typedef struct { uint8_t alpha, grey; } wg_grey;
typedef struct { char what; int high, w, h, foot; uint8_t from[WG_GLYPH_H], to[WG_GLYPH_H]; wg_grey px[WG_GLYPH_H][WG_GLYPH_W]; } wg_glyph;

/* high: without the edge, pixels. NULL: there is no drawing of it, or it is too large. It stays until many others were asked for. */
const wg_glyph *wg_glyph_of(char what, int high);

/* A character's width at that height, with the space to the next one, pixels. Every digit has the same: a clock stands still. 0: there is no drawing of it. */
int wg_glyph_width(char what, int high);

#endif
