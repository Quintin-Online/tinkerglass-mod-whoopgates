/*
 * keep.h — the saved lenses: one file in the mod's data folder, a line for each, by its name (TG_STORE_LENS_*).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_KEEP_H
#define WHOOPGATES_KEEP_H

#include "lens/lens.h"

/* The lens of that name, and the width and height of the pictures it was made from. 1; 0 when none is saved;
 * -1 when the file, or its line, cannot be read. */
int wg_lens_load(const char *folder, const char *name, double size[2], wg_lens *out);

/* The other one stays, if it can be read. 0, or -1 */
int wg_lens_save(const char *folder, const char *name, double w, double h, const wg_lens *l);

#endif
