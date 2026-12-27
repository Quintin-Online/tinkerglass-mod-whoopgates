// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/layer/hal.h"

#include <dlfcn.h>
#include <stddef.h>

#include "app.h"
#include "tgc.h"

#define CALL(name) { "duss_hal_" #name, offsetof(wg_hal, name) }
static const struct { const char *name; size_t at; } CALLS[] = {
    CALL(initialize), CALL(device_open), CALL(device_start),
    CALL(mem_alloc), CALL(mem_map),
    CALL(display_open), CALL(display_aquire_plane), CALL(display_release_plane),
    CALL(display_register_frame_cycle_callback), CALL(display_push_frame), CALL(display_plane_blending_set),
};

static void *find(void *lib, const char *name) {
    void *at = dlsym(lib, name);
    if (!at) tgc_log('E', WG_APP, "the display library has no %s", name);
    return at;
}

const wg_hal *wg_hal_load(void) {
    static wg_hal hal;
    static int started;
    static wg_hal_device devices[3] = { { .name = "/dev/ion0" }, { .name = "/dev/dji_display" } };
    if (started) return &hal;
    void *lib = dlopen("libduml_hal.so", RTLD_NOW | RTLD_GLOBAL);
    if (!lib) {
        tgc_log('E', WG_APP, "no display library: %s", dlerror());
        return NULL;
    }
    for (size_t i = 0; i < sizeof CALLS / sizeof *CALLS; i++)
        if (!(*(void **)(void *)((char *)&hal + CALLS[i].at) = find(lib, CALLS[i].name))) return NULL;
    if (!(devices[0].attach = find(lib, "duss_hal_attach_ion_mem")) || !(devices[0].detach = find(lib, "duss_hal_detach_ion_mem")) ||
        !(devices[1].attach = find(lib, "duss_hal_attach_disp")) || !(devices[1].detach = find(lib, "duss_hal_detach_disp"))) return NULL;
    int r = hal.initialize(devices);
    if (r) tgc_log('E', WG_APP, "the display library does not start: %d", r);
    started = !r;
    return started ? &hal : NULL;
}