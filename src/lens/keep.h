/*
 * keep.h — the saved lens: one file in the mod's data folder.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_KEEP_H
#define WHOOPGATES_KEEP_H

#include "lens/lens.h"

/* The lens, and the width and height of the pictures it was made from. 1; 0 when none is saved; -1 when the
 * file cannot be read as one. */
int wg_lens_load(const char *folder, double size[2], wg_lens *out);
int wg_lens_save(const char *folder, double w, double h, const wg_lens *l);    /* 0, or -1 */

#endif
