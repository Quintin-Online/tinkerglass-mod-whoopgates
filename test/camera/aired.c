/*
 * aired.c — a camera's picture as the goggles' panel shows it after analog video:
 *   aired <1280 x 240 picture> <cnr dB> <file for a 1440 x 1080 picture>...
 * Pictures are bytes, a pixel's brightness each. The scaling is bilinear, simpler than the Analog FPV mod's.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "air.h"

#define W 1440
#define H 1080
#define MOST 4

static double at(const picture *im, double x, double y) {
    x = fmin(fmax(x, 0), im->w - 1.001);
    y = fmin(fmax(y, 0), im->h - 1.001);
    int i = (int)x, j = (int)y;
    const uint8_t *p = im->px + j * im->w + i, *q = p + im->w;
    return (1 - y + j) * (p[0] + (x - i) * (p[1] - p[0])) + (y - j) * (q[0] + (x - i) * (q[1] - q[0]));
}

int main(int argc, char **argv) {
    int n = argc - 3;
    if (n < 1 || n > MOST) return 2;
    picture camera = picture_of(1280, AIR_LINES), field[MOST];
    FILE *in = fopen(argv[1], "r");
    if (!in) return 1;
    if (fread(camera.px, 1280, AIR_LINES, in) != AIR_LINES) return 1;
    fclose(in);
    air_fields(&camera, atof(argv[2]), field, n);
    for (int i = 0; i < n; i++) {
        FILE *out = fopen(argv[3 + i], "w");
        if (!out) return 1;
        for (int y = 0; y < H; y++) {
            uint8_t row[W];
            for (int x = 0; x < W; x++) row[x] = (uint8_t)(at(&field[i], (x + 0.5) * field[i].w / W - 0.5, (y + 0.5) * AIR_LINES / H - 0.5) + 0.5);
            fwrite(row, 1, W, out);
        }
        if (fclose(out)) return 1;
        free(field[i].px);
    }
    free(camera.px);
    return 0;
}
