/*
 * lens.h — how the drone's camera bends the picture: from a point before the camera to its pixel, and
 * from a pixel to the direction it looks in. A fisheye: the distance from the middle grows with the
 * angle a as a + k1 a^3 + k2 a^5 (the first terms of J. Kannala, S. Brandt, "A generic camera model and
 * calibration method for conventional, wide-angle, and fish-eye lenses", IEEE TPAMI 28(8), 2006, eq. 6).
 * Camera axes: x right, y down, z ahead.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LENS_H
#define WHOOPGATES_LENS_H

typedef struct { double fx, fy, cx, cy, k1, k2; } wg_lens;      /* pixels; k1, k2: none */

void wg_lens_pixel(const wg_lens *l, const double point[3], double pixel[2]);

/* How far from the picture's middle an angle from the lens's is seen, radians of its middle. */
double wg_lens_bend(const wg_lens *l, double a);

/* Pixels a radian in its middle, across and down as one. */
double wg_lens_focal(const wg_lens *l);

/* The largest angle from the middle, radians, up to which a larger angle is further out. */
double wg_lens_widest(const wg_lens *l);

/* Whether a point is no further from the lens's axis than an angle, radians. */
int wg_lens_within(double angle, const double p[3]);

/* The direction, of length 1. 0, or -1 when no direction ends at that pixel. */
int wg_lens_ray(const wg_lens *l, const double pixel[2], double ray[3]);

/* The same lens for a picture of another size: w, h it was made for, to_w, to_h it is wanted for. 0, or -1 when
 * that one has another shape: then the camera, or what is made of its picture, is another too. */
int wg_lens_scale(const wg_lens *l, double w, double h, double to_w, double to_h, wg_lens *out);

#endif
