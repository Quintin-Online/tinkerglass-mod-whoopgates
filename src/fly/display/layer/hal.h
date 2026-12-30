/*
 * hal.h — DJI's display library, libduml_hal.so. Its calls, the frame descriptor and the blending are as the
 * OverLap mod's src/pane.c has them (AGPL-3.0-or-later, https://github.com/juliensnz/tinkerglass-mod-overlap,
 * from tinkerglass's PC Display bridge), found there to work on the goggles.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_HAL_H
#define WHOOPGATES_HAL_H

#include <stdint.h>

#define WG_HAL_GFX1 6
#define WG_HAL_BY_NUMBER 6      /* how a layer is asked for by its number */
#define WG_HAL_ARGB8 20015

/* the frame descriptor: its size, and where its fields are */
#define WG_FRAME_SIZE 0x330
#define WG_FRAME_MEM 0x20
#define WG_FRAME_FORMAT 0x28
#define WG_FRAME_W 0x38
#define WG_FRAME_H 0x3c
#define WG_FRAME_STRIDE 0x40
#define WG_FRAME_ROWS 0x4c
#define WG_FRAME_BYTES 0x50
#define WG_FRAME_PLANES 0xb0
#define WG_FRAME(type, frame, at) (*(type *)(void *)((uint8_t *)(frame) + (at)))

typedef struct { const char *name; void *attach, *detach, *rsv; } wg_hal_device;
typedef int wg_hal_back(void *inst, int8_t plane, void *frame, void *user);
typedef struct __attribute__((packed)) {
    uint8_t enable, whole_alpha, pre_blend, pad0;
    uint32_t whole_alpha_value;
    uint8_t alg, order, pad1[2];
    uint32_t pos;
    int32_t x, y;
} wg_hal_blend;

/* Without display_close, which crashes when the process has started the library itself, and mem_free, which does after it (the platform's
 * device/lib/ui/ui.c, screen_close, on 01.00.1600). The end of the process gives everything back. */
typedef struct {
    int (*initialize)(wg_hal_device *);
    int (*device_open)(const char *, void *, void **);
    int (*device_start)(void *, void *);
    int (*mem_alloc)(void *, void **, uint32_t size, uint32_t align, uint32_t, uint32_t);
    int (*mem_map)(void *, void **);
    int (*display_open)(void *, void **, uint8_t);
    int (*display_aquire_plane)(void *, uint8_t, int8_t *);
    int (*display_release_plane)(void *, int8_t);
    int (*display_register_frame_cycle_callback)(void *, int8_t, wg_hal_back *, void *);
    int (*display_push_frame)(void *, int8_t, void *);
    int (*display_plane_blending_set)(void *, int8_t, void *);
} wg_hal;

/* The library, started once. NULL: the log says why. */
const wg_hal *wg_hal_load(void);

#endif
