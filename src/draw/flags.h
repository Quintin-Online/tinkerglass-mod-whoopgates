/*
 * flags.h — the outlines of two crossed chequered flags, drawn like a character (font.h).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FLAGS_H
#define WHOOPGATES_FLAGS_H

#include <stdint.h>

#define WG_FLAGS '\1'           /* as a character */
#define WG_FLAGS_WIDE 940       /* in the font's units, as high as a capital */

/* What is white: the poles and every other square. */
const int16_t *wg_flags_white(void);

/* All of them: what of it is not white is dark. */
const int16_t *wg_flags_whole(void);

#endif
