/*
 * tilt.h — which of the two tilts that fit a marker's corners is the right one.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TILT_H
#define WHOOPGATES_TILT_H

#include "see/markers/pose.h"

/* found, error: wg_pose_find's two answers, the better one first; want: where the marker was expected. The place of the one to take. */
int wg_tilt_choose(const wg_pose found[2], const double error[2], const wg_pose *want);

#endif
