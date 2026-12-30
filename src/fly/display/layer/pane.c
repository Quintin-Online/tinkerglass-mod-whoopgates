/*
 * pane.c — the overlay layer: three buffers that take turns, and only their changed tiles are written.
 * After the OverLap mod's src/pane.c (hal.h).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include "fly/display/layer/pane.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "fly/display/layer/hal.h"
#include "log/log.h"
#include "see/picture/lines.h"

#define BUFFERS 3
#define REFUSED_ERROR 25        /* refused in a row, about half a second of pictures; one now and then is not missed: the next follows */

struct wg_pane {
    const wg_hal *hal;
    void *ion, *device, *display;
    int8_t plane;
    int w, h, stride;                           /* stride: bytes */
    int place, asked;                           /* where the layer is, and where it was asked to last; 0: nowhere yet */
    struct { void *desc; uint8_t *at, *tiles; unsigned turn; } buffer[BUFFERS];      /* tiles: what it still shows; turn: which push it went with, 0: it is free */
    pthread_mutex_t lock;                       /* turn */
    unsigned turns, pushed, refused, in_a_row;  /* in_a_row: refused since the last one shown */
};

/* The display is done with a frame, and with those pushed before it: the ones it skips it does not give back
 * (the Analog FPV mod's view/screen.c, on_pop). */
static int back(void *inst, int8_t plane, const void *frame, void *user) {
    wg_pane *p = user;
    (void)inst; (void)plane;
    pthread_mutex_lock(&p->lock);
    unsigned turn = 0;
    for (int i = 0; i < BUFFERS; i++) if (p->buffer[i].desc == frame) turn = p->buffer[i].turn;
    for (int i = 0; i < BUFFERS; i++) if (p->buffer[i].turn <= turn) p->buffer[i].turn = 0;
    pthread_mutex_unlock(&p->lock);
    return 0;
}

static int buffer_open(wg_pane *p, int i) {
    uint32_t size = (uint32_t)(p->stride * p->h);
    void *d = p->buffer[i].desc = calloc(1, WG_FRAME_SIZE), *at = NULL;
    p->buffer[i].tiles = calloc((size_t)WG_TILES(p->w) * (size_t)WG_TILES(p->h), 1);
    if (!d || !p->buffer[i].tiles) return -1;
    int r = p->hal->mem_alloc(p->ion, &WG_FRAME(void *, d, WG_FRAME_MEM), size, 0x80, 0, 0);
    if (!r) r = p->hal->mem_map(WG_FRAME(void *, d, WG_FRAME_MEM), &at);
    if (r || !at) { wg_log_error("no memory for the overlay: %d", r); return -1; }
    p->buffer[i].at = at;
    p->buffer[i].turn = 0;
    memset(at, 0, size);
    wg_lines_out(at, size);
    WG_FRAME(uint32_t, d, WG_FRAME_FORMAT) = WG_HAL_ARGB8;
    WG_FRAME(uint32_t, d, WG_FRAME_W) = (uint32_t)p->w;
    WG_FRAME(uint32_t, d, WG_FRAME_H) = WG_FRAME(uint32_t, d, WG_FRAME_ROWS) = (uint32_t)p->h;
    WG_FRAME(uint32_t, d, WG_FRAME_STRIDE) = (uint32_t)p->stride;
    WG_FRAME(uint32_t, d, WG_FRAME_BYTES) = size;
    WG_FRAME(uint32_t, d, WG_FRAME_PLANES) = 1;
    return 0;
}

void wg_pane_place(wg_pane *p, int place) {
    if (p->place == place) return;
    /* every pixel its own alpha */
    wg_hal_blend blend = { .enable = 1, .whole_alpha_value = 255, .order = (uint8_t)place };
    const int r = p->hal->display_plane_blending_set(p->display, p->plane, &blend);
    if (!r) p->place = place;
    if (p->asked != place) {
        if (r) wg_log_error("the overlay cannot be at place %d: %d", place, r);
        else wg_log_info("the overlay is at place %d", place);
    }
    p->asked = place;
}

static int layer_open(wg_pane *p, int place) {
    uint32_t none = 0;
    int r = 0;
    if (!p->ion) {
        r = p->hal->device_open("/dev/ion0", &none, &p->ion);
        if (!r) r = p->hal->device_start(p->ion, &none);
    }
    if (r) { wg_log_error("no display memory: %d", r); return -1; }
    for (int i = 0; i < BUFFERS; i++) if (buffer_open(p, i) < 0) return -1;
    if (!p->display) {
        r = p->hal->device_open("/dev/dji_display", &none, &p->device);
        if (!r) r = p->hal->display_open(p->device, &p->display, 0);
    }
    if (r) { wg_log_error("the display does not open: %d", r); return -1; }
    int8_t plane = WG_HAL_GFX1;
    r = p->hal->display_aquire_plane(p->display, WG_HAL_BY_NUMBER, &plane);
    if (!r) p->plane = plane;
    if (r || plane != WG_HAL_GFX1) { wg_log_error("the overlay layer is taken: %d, layer %d", r, plane); return -1; }
    p->place = p->asked = 0;
    wg_pane_place(p, place);
    if (!p->place) return -1;
    r = p->hal->display_register_frame_cycle_callback(p->display, p->plane, back, p);
    if (r) wg_log_error("the overlay layer cannot be set up: %d", r);
    return r ? -1 : 0;
}

wg_pane *wg_pane_open(int w, int h, int place) {
    static wg_pane one = { .lock = PTHREAD_MUTEX_INITIALIZER, .plane = -1 };        /* there is one such layer */
    one.w = w;
    one.h = h;
    one.stride = (w * 4 + 255) & ~255;
    one.hal = wg_hal_load();
    if (one.hal && layer_open(&one, place) == 0) return &one;
    wg_pane_close(&one);
    return NULL;
}

/* A buffer the display does not have, or else the one it got first. */
static int take(wg_pane *p) {
    int i = 0;
    pthread_mutex_lock(&p->lock);
    for (int k = 1; k < BUFFERS; k++) if (p->buffer[k].turn < p->buffer[i].turn) i = k;
    p->buffer[i].turn = ++p->turns;
    pthread_mutex_unlock(&p->lock);
    return i;
}

/* What a buffer shows of something kept that is no longer there is to be written over, also when its mark comes again. */
static void outdate(wg_pane *p, const wg_canvas *c) {
    const int n = WG_TILES(p->w) * WG_TILES(p->h);
    for (int i = 0; i < BUFFERS; i++) {
        uint8_t *tiles = p->buffer[i].tiles;
        for (int k = 0; k < n; k++) tiles[k] = tiles[k] > WG_DRAWN && tiles[k] != c->tiles[k] ? WG_DRAWN : tiles[k];
    }
}

int wg_pane_show(wg_pane *p, const wg_canvas *c, wg_cost *cost) {
    double at = wg_cost_mark(cost);
    const int i = take(p);
    uint8_t *tiles = p->buffer[i].tiles;
    wg_box b;
    for (int k = 0; wg_tiles_run(tiles, c->tiles, p->w, p->h, &k, &b);) {               /* what this buffer still shows, and what is new */
        for (int y = b.y0; y < b.y1; y++) {
            uint8_t *to = p->buffer[i].at + (size_t)y * (size_t)p->stride + (size_t)b.x0 * 4;
            memcpy(to, c->px + (size_t)y * (size_t)c->w + b.x0, (size_t)(b.x1 - b.x0) * 4);
            wg_lines_out(to, (size_t)(b.x1 - b.x0) * 4);
        }
    }
    memcpy(tiles, c->tiles, (size_t)WG_TILES(p->w) * (size_t)WG_TILES(p->h));
    outdate(p, c);
    wg_lines_done();
    at = wg_cost_part(cost, WG_COPY_OUT, at);
    void *d = p->buffer[i].desc;
    int r = p->hal->display_push_frame(p->display, p->plane, d);
    wg_cost_part(cost, WG_PUSH, at);
    if (!r) {
        p->in_a_row = 0;
        if (!p->pushed++) wg_log_info("the overlay shows: %d x %d", p->w, p->h);
        return 0;
    }
    p->refused++;
    if (++p->in_a_row == REFUSED_ERROR) wg_log_error("the display refuses the overlay: %d", r);
    pthread_mutex_lock(&p->lock);
    p->buffer[i].turn = 0;
    pthread_mutex_unlock(&p->lock);
    return -1;
}

/* Everything but the layer stays until the process ends: hal.h. */
void wg_pane_close(wg_pane *p) {
    if (p->plane >= 0) p->hal->display_release_plane(p->display, p->plane);
    p->plane = -1;
    if (p->pushed || p->refused) wg_log_info("the overlay is closed: %u shown, %u refused", p->pushed, p->refused);
    p->pushed = p->refused = p->in_a_row = 0;
}
