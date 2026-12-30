/*
 * flown.h — which lens the drone flown now has: an analog one's while the Analog FPV mod runs, else a digital one's.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FLOWN_H
#define WHOOPGATES_FLOWN_H

/* Its name, for wg_lens_load and wg_lens_save (keep.h). */
const char *wg_lens_flown(void);

#endif
