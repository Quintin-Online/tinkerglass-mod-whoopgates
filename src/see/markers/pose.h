/*
 * pose.h — where a flat sheet is and how it is turned, from the pixels its points are seen at.
 * Sheet axes, for who faces it: x right, y down, z away; mm.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_POSE_H
#define WHOOPGATES_POSE_H

#include "lens/lens.h"

typedef struct { double turn[3], at[3]; } wg_pose;      /* turn: axis times angle, radians; at: mm */

wg_pose wg_pose_of(const double p[6]);  /* from its numbers in a row, as wg_fit has them */

double wg_dot(const double a[3], const double b[3]);

/* turn: axis times angle, radians */
void wg_turn(const double turn[3], const double in[3], double out[3]);
double wg_turn_size(const double turn[3]);
/* turn, and then by: as one. out can be one of them */
void wg_turn_after(const double by[3], const double turn[3], double out[3]);

/* the camera turned: where the sheet is then, and how it is turned. turn: what that does to a point seen from the camera */
void wg_pose_turn(wg_pose *p, const double turn[3]);

/* a point of the sheet, in the camera's axes */
void wg_pose_point(const wg_pose *p, const double on_sheet[3], double point[3]);

/* where the camera is, on the sheet's axes */
void wg_pose_camera(const wg_pose *p, double on_sheet[3]);

/* how far each of n points is from where it is seen: x and y, pixels */
void wg_pose_errors(const wg_lens *l, const wg_pose *p, const double (*on_sheet)[2], const double (*pixels)[2], int n, double *errors);

/* A flat thing seen small looks nearly the same tilted one way and the other, so there are two answers,
 * the better one first; error: their root mean square, pixels. n: at least 4 points. 0, or -1: none. */
int wg_pose_find(const wg_lens *l, const double (*on_sheet)[2], const double (*pixels)[2], int n, wg_pose out[2], double error[2]);

#endif
