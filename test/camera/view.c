// SPDX-License-Identifier: AGPL-3.0-or-later
#define _GNU_SOURCE
#include "view.h"

#include <math.h>
#include <stdlib.h>

#include "noise.h"
#include "print/tag.h"

#define PAPER_W 210.0
#define PAPER_H 297.0
#define WHITE 200.0f
#define BLACK 40.0f
#define ROOM 110.0f
#define SUB 4                   /* rays a pixel, each way */

static double rad(double degrees) { return degrees * M_PI / 180; }

/* what is on the sheet at u, v mm from the marker's middle, v downwards */
static float ink(int marker, double cell, double u, double v) {
    if (fabs(u) > PAPER_W / 2 || fabs(v) > PAPER_H / 2) return ROOM;
    int x = (int)floor(u / cell + WG_TAG_CELLS / 2.0), y = (int)floor(v / cell + WG_TAG_CELLS / 2.0);
    if (x < 0 || y < 0 || x >= WG_TAG_CELLS || y >= WG_TAG_CELLS) return WHITE;
    return wg_tag_black(marker, y, x) ? BLACK : WHITE;
}

static void blur(float *p, int n, int step, double sigma, float *tmp) {
    if (sigma <= 0) return;
    int r = (int)ceil(3 * sigma);
    for (int i = 0; i < n; i++) {
        double sum = 0, all = 0;
        for (int k = -r; k <= r; k++) {
            int j = i + k < 0 ? 0 : i + k >= n ? n - 1 : i + k;
            double g = exp(-k * k / (2 * sigma * sigma));
            sum += g * p[j * step];
            all += g;
        }
        tmp[i] = (float)(sum / all);
    }
    for (int i = 0; i < n; i++) p[i * step] = tmp[i];
}

picture view_sheet(const view_camera *cam, int marker, double black_mm, double away_mm, double aside, double turned,
                   unsigned seed) {
    int w = cam->w, h = cam->h;
    double per = rad(cam->fov) / 2 / hypot(0.5 * 4 / 3, 0.5);           /* radians for a picture's height */
    double a = rad(aside) + (uniform(&seed) - 0.5) * 2 * per / h, up = (uniform(&seed) - 0.5) * 2 * per / h;
    double c[3] = { sin(a) * cos(up), sin(up), cos(a) * cos(up) };      /* towards the marker's middle */
    double t = a + rad(turned), across[3] = { cos(t), 0, -sin(t) }, out[3] = { sin(t), 0, cos(t) };
    double cell = black_mm / WG_TAG_CELLS;
    double near = cos(atan(hypot(PAPER_W, PAPER_H) / 2 / away_mm) + 4 * per / h);
    float *lum = malloc(sizeof *lum * (size_t)w * (size_t)h), *tmp = malloc(sizeof *tmp * (size_t)(w > h ? w : h));
    picture im = picture_of(w, h);
    if (!lum || !tmp) abort();
    for (int i = 0; i < w * h; i++) {
        float sum = 0;
        for (int s = 0; s < SUB * SUB; s++) {
            double x = ((i % w + (s % SUB + 0.5) / SUB) / w - 0.5) * 4 / 3, y = (i / w + (s / SUB + 0.5) / SUB) / h - 0.5;
            double r = hypot(x, y), k = r > 0 ? sin(r * per) / r : per, d[3] = { x * k, y * k, cos(r * per) };
            double toward = d[0] * c[0] + d[1] * c[1] + d[2] * c[2], facing = d[0] * out[0] + d[2] * out[2];
            if (toward < near || facing <= 0) {
                if (!s) { sum = ROOM * SUB * SUB; break; }
                sum += ROOM;
                continue;
            }
            double far = away_mm * (c[0] * out[0] + c[2] * out[2]) / facing, p[3];
            for (int j = 0; j < 3; j++) p[j] = far * d[j] - away_mm * c[j];
            sum += ink(marker, cell, p[0] * across[0] + p[2] * across[2], p[1]);
        }
        lum[i] = sum / (SUB * SUB);
    }
    for (int y = 0; y < h; y++) blur(lum + y * w, w, 1, cam->blur_x, tmp);
    for (int x = 0; x < w; x++) blur(lum + x, h, w, cam->blur_y, tmp);
    for (int i = 0; i < w * h; i++) {
        double v = lum[i] + (cam->noise > 0 ? cam->noise * gauss(&seed) : 0);
        im.px[i] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v + 0.5);
    }
    free(lum);
    free(tmp);
    return im;
}
