// hold.c once more, counting the rows and columns of cells it looks up in the picture: the same work on every computer and in every build.
// SPDX-License-Identifier: AGPL-3.0-or-later
#include <math.h>

long looked;
#define fmin(a, b) (looked++, fmin(a, b))
#define wg_hold_keep looked_keep
#define wg_hold_find looked_find
#define wg_hold_off looked_off
#include "see/markers/hold.c"
