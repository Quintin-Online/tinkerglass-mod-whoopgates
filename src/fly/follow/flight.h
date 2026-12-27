/*
 * flight.h — the markers in the picture: from those found in it to where each is, was, and is to be looked for.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FLIGHT_H
#define WHOOPGATES_FLIGHT_H

#include "course/course.h"
#include "draw/neon.h"
#include "fly/follow/track.h"
#include "lens/lens.h"
#include "see/markers/find.h"
#include "see/markers/hold.h"

typedef struct { int number; wg_box box; double x, y; } wg_window;        /* x, y: where the marker's middle is expected */
typedef struct {
    wg_lens lens;
    double widest;              /* wg_lens_widest */
    int w, h;                   /* the picture */
    wg_track track[TG_GATE_MAX];        /* a marker's at its number - 1 */
    wg_track hint[TG_GATE_MAX];         /* the same, from a picture some time ago: only where to look */
    wg_held held[TG_GATE_MAX];          /* what it looked like */
    int64_t read_ms[TG_GATE_MAX];       /* when its number was read last */
    int n, met[TG_GATE_MAX];            /* the places above that are in use: of the markers seen so far */
} wg_flight;

/* lens: for a picture of w x h */
void wg_flight_begin(wg_flight *f, const wg_lens *lens, int w, int h);

/* the markers found in the picture taken at ms */
void wg_flight_see(wg_flight *f, const wg_mark *marks, int n, int64_t ms);

/* The markers read in a window's part of the picture taken at ms; its own is looked for by what it looked like when it was not read. 1 when it was. */
int wg_flight_part(wg_flight *f, const wg_window *w, const wg_part *p, const wg_mark *marks, int n, int64_t ms);

/* Markers found in a picture some time ago: where to look too for those not read now. */
void wg_flight_hint(wg_flight *f, const wg_mark *marks, int n, int64_t now);

/* Where to look for the known markers at ms. How many of the at most max. */
int wg_flight_windows(const wg_flight *f, int64_t ms, wg_window *out, int max);

/* The picture's part of a canvas of w x h; dx, dy: from a pixel of the picture to its place there. */
wg_box wg_flight_box(const wg_flight *f, int w, int h, int dx, int dy);

/* A point of a marker's sheet in the picture, and how far it is from the lens. 0, or -1 when the lens does not see it. */
int wg_flight_spot(const wg_flight *f, const wg_pose *p, double x, double y, double pixel[2], double *away);

#endif
