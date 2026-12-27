// DJI's display library for the tests. What is pushed to the overlay is written to the file WG_PANE; every call to
// the file HAL_CALLS; the call named in HAL_FAIL fails. HAL_KEEPS: frames are never given back.
// HAL_SKIPS=",2,5,": the second and fifth are neither shown nor given back. HAL_REFUSES, as that: refused with -1001. HAL_NOT_AT="2": place 2 is refused. "place 1": where the layer was asked to; "over": the one on the panel was written over. SPDX-License-Identifier: AGPL-3.0-or-later
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fly/display/layer/hal.h"

typedef struct { uint32_t size; uint8_t *at; } memory;
static struct { wg_hal_back *back; void *user, *shown; } layer;

static int called(const char *name) {
    const char *fail = getenv("HAL_FAIL"), *log = getenv("HAL_CALLS");
    FILE *f = log ? fopen(log, "a") : NULL;
    if (f) { fprintf(f, "%s\n", name); fclose(f); }
    return fail && !strcmp(fail, name) ? -7 : 0;
}

int duss_hal_attach_ion_mem(void); int duss_hal_detach_ion_mem(void); int duss_hal_attach_disp(void); int duss_hal_detach_disp(void);
int duss_hal_attach_ion_mem(void) { return 0; }
int duss_hal_detach_ion_mem(void) { return 0; }
int duss_hal_attach_disp(void) { return 0; }
int duss_hal_detach_disp(void) { return 0; }

#define HAL(name, ...) int duss_hal_##name(__VA_ARGS__); int duss_hal_##name(__VA_ARGS__)
HAL(initialize, wg_hal_device *d) { return d[0].attach && d[1].detach && !d[2].name ? called("initialize") : -1; }
HAL(device_open, const char *name, void *cfg, void **h) {
    (void)cfg;
    int r = called(strstr(name, "ion") ? "ion_open" : "device_open");
    if (!r) *h = malloc(1);
    return r;
}
HAL(device_start, void *h, void *cfg) { (void)h; (void)cfg; return called("device_start"); }
HAL(mem_alloc, void *ion, void **mem, uint32_t size, uint32_t align, uint32_t a, uint32_t b) {
    (void)ion; (void)align; (void)a; (void)b;
    int r = called("mem_alloc");
    if (r) return r;
    memory *m = malloc(sizeof *m);
    *m = (memory){ size, malloc(size) };
    memset(m->at, 0x5a, size);                  /* what was there before */
    *mem = m;
    return 0;
}
HAL(mem_map, void *mem, void **at) { int r = called("mem_map"); if (!r) *at = ((memory *)mem)->at; return r; }
/* not to be called: hal.h */
HAL(mem_free, void *mem) { free(((memory *)mem)->at); free(mem); return called("mem_free"); }
HAL(display_open, void *device, void **display, uint8_t vop) { (void)device; (void)vop; int r = called("display_open"); if (!r) *display = malloc(1); return r; }
HAL(display_close, void *device, void **display) { (void)device; free(*display); return called("display_close"); }
HAL(display_aquire_plane, void *display, uint8_t mode, int8_t *plane) {
    (void)display;
    int r = called("display_aquire_plane");
    if (getenv("HAL_OTHER_PLANE")) *plane = 5;
    return mode == WG_HAL_BY_NUMBER ? r : -1;
}
HAL(display_release_plane, void *display, int8_t plane) {
    (void)display; (void)plane;
    if (getenv("WG_PANE")) remove(getenv("WG_PANE"));
    memset(&layer, 0, sizeof layer);
    return called("display_release_plane");
}
HAL(display_register_frame_cycle_callback, void *display, int8_t plane, wg_hal_back *back, void *user) {
    (void)display; (void)plane;
    layer.back = back;
    layer.user = user;
    return called("display_register_frame_cycle_callback");
}
HAL(display_plane_blending_set, void *display, int8_t plane, void *blend) {
    (void)display; (void)plane;
    const wg_hal_blend *b = blend;
    char place[16];
    snprintf(place, sizeof place, "place %d", b->order);
    called(place);
    if (getenv("HAL_NOT_AT") && atoi(getenv("HAL_NOT_AT")) == b->order) return -7;
    return b->enable && !b->whole_alpha && (b->order == 1 || b->order == 2) ? called("display_plane_blending_set") : -1;       /* 0 is the video's, and there are three */
}
#ifndef WITHOUT_PUSH
HAL(display_push_frame, void *display, int8_t plane, void *frame) {
    const uint32_t w = WG_FRAME(uint32_t, frame, WG_FRAME_W), h = WG_FRAME(uint32_t, frame, WG_FRAME_H), stride = WG_FRAME(uint32_t, frame, WG_FRAME_STRIDE);
    const memory *m = WG_FRAME(void *, frame, WG_FRAME_MEM);
    char part[4096];
    int r = called("display_push_frame");
    char name[32];
    (void)display;
    snprintf(name, sizeof name, "frame %p", frame);
    called(name);
    if (frame == layer.shown) called("over");
    static int turn;
    snprintf(name, sizeof name, ",%d,", ++turn);
    if (getenv("HAL_REFUSES") && strstr(getenv("HAL_REFUSES"), name)) return -1001;
    if (getenv("HAL_SKIPS") && strstr(getenv("HAL_SKIPS"), name)) return r;
    if (r || plane != WG_HAL_GFX1 || WG_FRAME(uint32_t, frame, WG_FRAME_FORMAT) != WG_HAL_ARGB8 || m->size < stride * h) return r ? r : -1;
    if (getenv("WG_PANE")) {
        snprintf(part, sizeof part, "%s.part", getenv("WG_PANE"));
        FILE *f = fopen(part, "w");
        for (uint32_t y = 0; y < h; y++) fwrite(m->at + y * stride, 4, w, f);
        fclose(f);
        rename(part, getenv("WG_PANE"));
    }
    if (layer.shown && !getenv("HAL_KEEPS")) layer.back(NULL, plane, layer.shown, layer.user);
    layer.shown = frame;
    return 0;
}
#endif