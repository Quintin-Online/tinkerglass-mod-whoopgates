// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/picture/panel.h"

#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "log/log.h"
#include "see/picture/half.h"
#include "see/picture/lines.h"
#include "see/picture/memory.h"
#include "see/picture/small.h"
#include "text/number.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

#define TEXT 65536
#define MAPS 8                  /* the video's buffers take turns: each is mapped once */
#define PAGE 4096u
#define LAYERS_MS WG_NO_PICTURE_MS      /* which layers are on is asked so often; where the picture is, each time */

struct wg_panel {
    wg_memory ranges;
    int refused;                /* the log was told of a picture outside them */
    int memory, next;
    struct { uint64_t from; size_t size; const uint8_t *at; } map[MAPS];
    char regcfg[TEXT], plane[TEXT];
    int64_t asked;              /* when plane was read, ms; 0: not yet */
    int menus;                  /* the place of DJI's menus the log was told; 0: none */
};

/* A register's number in the text of one display controller, which ends where the next one's begins. */
static int reg(const char *text, const char *name, long long *out) {
    char key[64];
    int n = snprintf(key, sizeof key, "\"%s\"", name);
    const char *at = strstr(text, key), *next = strstr(text + 1, "vop_id: ");
    if (!at || (next && at > next)) return -1;
    at += n + (int)strspn(at + n, " ");
    return *at++ == ':' ? wg_number(&at, LLONG_MIN, LLONG_MAX, out) : -1;
}

/* Where what is in the text of the layer called head ("plane 4 -") on the goggles' own panel; NULL: not there, or the layer is off. */
static const char *layer_has(const char *plane, const char *head, const char *what) {
    const char *vop = strstr(plane, "VOP 0"), *next = vop ? strstr(vop + 1, "VOP ") : NULL, *at = vop ? strstr(vop, head) : NULL;
    if (!at || (next && at > next)) return NULL;
    const char *end = strstr(at + 1, "plane "), *on = strstr(at, "actually enabled"), *has = strstr(at, what);
    return on && has && (!end || (on < end && has < end)) ? has : NULL;
}

/* the video layer is on, and in the one format the platform's screenshot reads too */
static int shown(const char *plane) { return layer_has(plane, "plane 4 -", "fmt: yuv420sp-8,") != NULL; }

int wg_video_parse(const char *regcfg, const char *plane, wg_video *v) {
    long long r[8], crop = 0, crop_x = 0, crop_y = 0;
    static const char *const names[8] = { "frame_fmt0_hactive", "frame_fmt0_vactive", "video_res_hsize", "video_res_vsize", "video_y_stride_stride",
                                          "video_rd_y_y_addr_addr", "video_offset_hoffset", "video_offset_voffset" };
    const char *vop = strstr(regcfg, "vop_id: 0");
    if (!vop || !shown(plane)) return -1;
    for (int i = 0; i < 8; i++) if (reg(vop, names[i], &r[i]) < 0) return -1;
    if (reg(vop, "video_crop_en", &crop) == 0 && crop && (reg(vop, "video_crop_hoffset", &crop_x) < 0 || reg(vop, "video_crop_voffset", &crop_y) < 0)) return -1;
    for (int i = 0; i < 4; i++) if (r[i] < 1 || r[i] > 4096) return -1;
    if (r[4] < r[2] || r[4] > 8192 || r[5] < 1) return -1;
    *v = (wg_video){ (int)r[0], (int)r[1], (int)r[2], (int)r[3], (int)r[4], (uint64_t)r[5] * 16, (int)(r[6] - crop_x), (int)(r[7] - crop_y) };
    return 0;
}

/* 0, or -1: it is not known what is memory. */
static int ranges_read(wg_memory *out) {
    char path[TGC_PATH_MAX];
    static char text[TEXT];
    if (tgc_read(tgc_path(path, sizeof path, TG_MEMORY_RANGES), text, sizeof text) >= 0) wg_memory_parse(text, out);
    return out->n ? 0 : -1;
}

wg_panel *wg_panel_open(void) {
    char path[TGC_PATH_MAX];
    wg_memory ranges = { 0 };
    if (ranges_read(&ranges) < 0) {
        wg_log_error("the picture is not read: it is not known what is memory (%s)", TG_MEMORY_RANGES);
        return NULL;
    }
    int memory = open(tgc_path(path, sizeof path, TG_PATH_DEV_MEM), O_RDONLY | O_CLOEXEC);
    if (memory < 0) {
        wg_log_error_why("cannot open the panel's memory");
        return NULL;
    }
    wg_panel *p = calloc(1, sizeof *p);
    if (!p) { close(memory); return NULL; }
    p->memory = memory;
    p->ranges = ranges;
    return p;
}

static uint64_t bytes(const wg_video *v) { return (uint64_t)v->stride * (uint64_t)v->h; }

/* Whether the picture may be read: all of it is memory. */
static int in_memory(wg_panel *p, const wg_video *v) {
    if (wg_memory_holds(&p->ranges, v->address, bytes(v))) return 1;
    if (!p->refused++) wg_log_error("the picture is not in the goggles' memory: %llx to %llx", (unsigned long long)v->address, (unsigned long long)(v->address + bytes(v) - 1));
    return 0;
}

int wg_panel_look(wg_panel *p, wg_video *v) {
    char path[TGC_PATH_MAX];
    if (tgc_read(tgc_path(path, sizeof path, TG_DISPLAY_REGCFG), p->regcfg, TEXT) < 0) return -1;
    const int64_t now = tgc_mono_ms();
    if (!p->asked || now - p->asked >= LAYERS_MS) {
        p->asked = 0;
        if (tgc_read(tgc_path(path, sizeof path, TG_DISPLAY_PLANE), p->plane, TEXT) < 0) return -1;
        p->asked = now;
    }
    return wg_video_parse(p->regcfg, p->plane, v) == 0 && in_memory(p, v) ? 0 : -1;
}

int wg_panel_place(wg_panel *p) {
    static const char order[] = "order: ";
    const char *at = layer_has(p->plane, "plane 5 -", order);
    long long told = 0;
    if (at) { at += strlen(order); (void)wg_number(&at, INT_MIN, INT_MAX, &told); }        /* else it stays 0 */
    const int menus = (int)told, place = menus && menus != 2 ? 2 : 1;
    if (menus && menus != p->menus) wg_log_info("DJI's menus at place %d%s: the gates go to place %d", menus, menus < 0 ? " (dropped by the display)" : "", place);
    p->menus = menus;
    return place;
}

static void unmap(wg_panel *p, int i) {
    if (p->map[i].at) munmap((void *)(uintptr_t)p->map[i].at, p->map[i].size);
    p->map[i].at = NULL;
}

static const uint8_t *mapped(wg_panel *p, uint64_t from, size_t size) {
    for (int i = 0; i < MAPS; i++) if (p->map[i].at && p->map[i].from == from && p->map[i].size == size) return p->map[i].at;
    void *at = mmap(NULL, size, PROT_READ, MAP_SHARED, p->memory, (off_t)from);
    if (at == MAP_FAILED) return NULL;
    int i = p->next;
    p->next = (i + 1) % MAPS;
    unmap(p, i);
    p->map[i].from = from;
    p->map[i].size = size;
    p->map[i].at = at;
    return at;
}

/* The memory of w x h pixels from x, y on, of which one of so many rows is to be read, as it is now. NULL: it cannot be read. */
static const uint8_t *fresh(wg_panel *p, const wg_video *v, int x, int y, int w, int h, int every) {
    if (x < 0 || y < 0 || w < 1 || h < 1 || x + w > v->w || y + h > v->h) return NULL;
    size_t in = (size_t)(v->address % PAGE), size = in + (size_t)bytes(v), stride = (size_t)v->stride;
    const uint8_t *at = mapped(p, v->address - in, (size + PAGE - 1) / PAGE * PAGE);
    if (!at) return NULL;
    at += in + (size_t)y * stride + (size_t)x;
    for (int i = 0; i < h; i += every) wg_lines_drop(at + (size_t)i * stride, (size_t)w);
    wg_lines_done();
    return at;
}

int wg_panel_copy(wg_panel *p, const wg_video *v, int x, int y, int w, int h, uint8_t *to, int to_stride) {
    const uint8_t *at = fresh(p, v, x, y, w, h, 1);
    if (!at) return -1;
    for (int i = 0; i < h; i++) memcpy(to + (size_t)i * (size_t)to_stride, at + (size_t)i * (size_t)v->stride, (size_t)w);
    return 0;
}

int wg_panel_half(wg_panel *p, const wg_video *v, uint8_t *half) {
    const uint8_t *at = fresh(p, v, 0, 0, v->w, v->h, 2);
    if (!at) return -1;
    wg_half(at, v->stride, v->w, v->h, half);
    return 0;
}

int wg_panel_small(wg_panel *p, const wg_video *v, uint8_t *small) {
    int rows;
    const int step = wg_small_step(v->w, v->h, &rows), first = step / 2;
    const uint8_t *at = rows ? fresh(p, v, 0, first, v->w, step * (rows - 1) + 1, step) : NULL;
    if (!at) return -1;
    wg_small(at - (size_t)first * (size_t)v->stride, v->stride, v->w, v->h, small);
    return 0;
}

void wg_panel_close(wg_panel *p) {
    for (int i = 0; i < MAPS; i++) unmap(p, i);
    close(p->memory);
    free(p);
}
