/*
 * view.h — a gate's printed sheet as a drone's camera would show it: a simulation, for the tests.
 * The lens is an ideal fisheye (the angle from the middle grows evenly with the distance from the
 * picture's middle) and fov its angle from corner to corner. No motion blur, no uneven light.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TEST_VIEW_H
#define WHOOPGATES_TEST_VIEW_H

#include "picture.h"
#include "tg_whoopgates_contract.h"

/* the simulated sheets' paper, mm: the contract's first one, A4 */
#define VIEW_PAPER_W (((const double[])TG_PAPER_WIDTH_MM)[0])
#define VIEW_PAPER_H (((const double[])TG_PAPER_HEIGHT_MM)[0])

typedef struct {
    int w, h;                   /* pixels of a 4:3 picture, which need not be square */
    double fov;                 /* degrees */
    double blur_x, blur_y;      /* standard deviation, pixels */
    double noise;               /* standard deviation, in luma steps of 255 */
} view_camera;

/* The marker, its black square black_mm wide, on A4 paper.
 * away_mm: from the lens; aside: degrees it stands to the right of the picture's middle;
 * turned: degrees it is turned away from facing the lens. seed: another noise, and a slightly other place. */
picture view_sheet(const view_camera *cam, int marker, double black_mm, double away_mm, double aside, double turned,
                   unsigned seed);

#endif
