/*
 * tilt.h — which of the two tilts that fit a marker's corners is the right one.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TILT_H
#define WHOOPGATES_TILT_H

#include "see/markers/pose.h"

/* found: wg_pose_find's two answers; want: where the marker was expected. The place of the one that is more like it. */
int wg_tilt_nearer(const wg_pose found[2], const wg_pose *want);

/* The other tilt is believed once it fitted better for long enough: doubt adds that up from reading to reading, 0 at the start. kept, other: how badly the two fit now, pixels.
 * 1 when the other one is to be taken from now on; doubt is 0 again then. */
int wg_tilt_other(double *doubt, double kept, double other);

#endif
