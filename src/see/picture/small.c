// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/picture/small.h"

#include <stddef.h>

int wg_small_step(int w, int h, int *rows) {
    const int step = w / WG_SMALL_W, fit = step ? h / step : 0;
    *rows = fit < WG_SMALL_H ? fit : WG_SMALL_H;
    return step;
}

void wg_small(const uint8_t *restrict picture, int stride, int w, int h, uint8_t small[restrict WG_SMALL_W * WG_SMALL_H]) {
    int rows;
    const int step = wg_small_step(w, h, &rows);
    for (int y = 0; y < rows; y++) {
        const uint8_t *row = picture + (size_t)(y * step + step / 2) * (size_t)stride;
        for (int x = 0; x < WG_SMALL_W; x++) {
            int sum = step / 2;
            for (int i = 0; i < step; i++) sum += row[x * step + i];
            small[y * WG_SMALL_W + x] = (uint8_t)(sum / step);
        }
    }
}
