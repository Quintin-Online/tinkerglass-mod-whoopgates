/*
 * panel.h — the camera's picture as the goggles show it, digital and analog alike: the display
 * controller's video layer, read from memory as the platform's own screenshot does
 * (host/core/src/screen.ts, panelShot). Only ever read.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PANEL_H
#define WHOOPGATES_PANEL_H

#include <stdint.h>

typedef struct {
    int panel_w, panel_h;       /* the panel's mode */
    int w, h, stride;           /* the picture in memory: a byte of brightness a pixel */
    uint64_t address;
    int dx, dy;                 /* from a pixel of the picture to its place on the panel */
} wg_video;

/* From the texts of /proc/display/regcfg and /proc/display/plane. 0, or -1: no video on the panel that can be read. */
int wg_video_parse(const char *regcfg, const char *plane, wg_video *out);

#define WG_NO_PICTURE_MS 100    /* without a picture, so long until the next look */

typedef struct wg_panel wg_panel;
wg_panel *wg_panel_open(void);          /* NULL: the log says why */
int wg_panel_look(wg_panel *p, wg_video *out);          /* what the panel shows now; as wg_video_parse */
/* The brightness of w x h pixels from x, y on. 0, or -1. */
int wg_panel_copy(wg_panel *p, const wg_video *v, int x, int y, int w, int h, uint8_t *to, int to_stride);
void wg_panel_close(wg_panel *p);

#endif
