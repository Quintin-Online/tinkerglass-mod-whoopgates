// SPDX-License-Identifier: AGPL-3.0-or-later
#include "lens/flown.h"

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include "tg_contract.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

/* Its service has the lock as long as it runs, and allows for others that look (the Analog FPV mod, 740ea16: view/service.c:359, entry.c:338). */
static int analog_runs(void) {
    char file[TGC_PATH_MAX];
    const int fd = open(tgc_path(file, sizeof file, TG_PATH_ANALOG_DIR "/" TG_ANALOG_LOCK), O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;
    const int runs = flock(fd, LOCK_SH | LOCK_NB) != 0;
    close(fd);
    return runs;
}

const char *wg_lens_flown(void) { return analog_runs() ? TG_STORE_LENS_ANALOG : TG_STORE_LENS_DIGITAL; }
