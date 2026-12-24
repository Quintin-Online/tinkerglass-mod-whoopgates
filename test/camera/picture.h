/*
 * picture.h — a picture of the simulated cameras: a byte a pixel, row after row.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TEST_PICTURE_H
#define WHOOPGATES_TEST_PICTURE_H

#include <stdint.h>
#include <stdlib.h>

typedef struct { int w, h; uint8_t *px; } picture;      /* px: to be freed */

static inline picture picture_of(int w, int h) {
    picture p = { w, h, calloc((size_t)w, (size_t)h) };
    if (!p.px) abort();
    return p;
}

#endif
