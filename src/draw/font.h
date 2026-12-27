/*
 * font.h — the outlines of the characters that are written over the video.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FONT_H
#define WHOOPGATES_FONT_H

#include <stdint.h>

#define WG_FONT_CAP 668         /* the height of a digit or a capital, in the font's units */

/* wide: from its left end to the next one's. outline: of each closed line the number of its points, then their x and y, from the left end and from the line it stands on up; at the end 0.
 * What lies inside is on one side of the lines round it, a hole's go the other way round. */
typedef struct { char what; int16_t wide; const int16_t *outline; } wg_font_char;

/* NULL: there is none. */
const wg_font_char *wg_font_of(char what);

#endif
