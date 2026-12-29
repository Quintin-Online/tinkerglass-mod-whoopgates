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
/* What the panel shows now; as wg_video_parse, and -1 also for a picture that is not in the goggles' memory: it is not to be read, the log says so once. */
int wg_panel_look(wg_panel *p, wg_video *out);
/* The overlay's place among the display's layers, as of the last look: 1, over the video and under DJI's menus; 2 when those are not at 2
 * themselves. DJI's AR service, started again, takes 2 and moves them to 1 (the goggles' kernel log, 01.00.1600). Two layers at one place:
 * the display drops one (tinkerglass, device/core/display/layers.h). The log says when the menus have moved. */
int wg_panel_place(wg_panel *p);
/* The brightness of w x h pixels from x, y on. 0, or -1. */
int wg_panel_copy(wg_panel *p, const wg_video *v, int x, int y, int w, int h, uint8_t *to, int to_stride);
/* All of it as wg_half has it, straight from the memory. 0, or -1. */
int wg_panel_half(wg_panel *p, const wg_video *v, uint8_t *half);
/* The few numbers of it that how the camera turned is measured from, as wg_small has them. 0, or -1. */
int wg_panel_small(wg_panel *p, const wg_video *v, uint8_t *small);
void wg_panel_close(wg_panel *p);

#endif
