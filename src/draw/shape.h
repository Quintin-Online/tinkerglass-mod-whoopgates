/*
 * shape.h — a gate's line, beside, above or below its marker: points on the marker's sheet (pose.h's axes, mm from the
 * marker's middle).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SHAPE_H
#define WHOOPGATES_SHAPE_H

#include "course/course.h"

#define WG_SHAPE_POINTS 96

typedef struct { int n, closed; double at[WG_SHAPE_POINTS][2]; } wg_shape;

/* The tube's middle line; the opening inside the tube has the gate's size. */
void wg_shape_make(const wg_gate *g, wg_shape *out);

/* The opening's middle, on the marker's axes, and how far it is from there to its edge; mm. */
void wg_shape_opening(const wg_gate *g, double middle[2], double *half);

#endif
