/*
 * track.h — one gate's marker over time: steadier than single pictures, and a little ahead of them.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TRACK_H
#define WHOOPGATES_TRACK_H

#include <stdint.h>

#include "see/markers/pose.h"

/* moves: turning and moving are known too, per ms; doubt: whether its tilt is the right one of two (tilt.h) */
typedef struct { int known, moves; int64_t ms; wg_pose pose; double turning[3], moving[3], doubt; } wg_track;

/* found, error: wg_pose_find's two answers for the picture taken at ms */
void wg_track_see(wg_track *t, const wg_pose found[2], const double error[2], int64_t ms);

/* Where the marker is at ms, or would be: when it is not seen it goes on as it did, slower and slower. 0, or -1 when it was not seen for too long. */
int wg_track_at(const wg_track *t, int64_t ms, wg_pose *out);

/* The same for looking for it: also when it was seen only once, some time ago. */
int wg_track_near(const wg_track *t, int64_t ms, wg_pose *out);

#endif
