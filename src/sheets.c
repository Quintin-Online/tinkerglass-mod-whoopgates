/*
 * sheets.c — the program behind the mod's page in the web app: the page starts it, opens a stream to it and says which gates; it puts
 * their sheets on the microSD card, says how that went, and ends.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "app.h"
#include "log/log.h"
#include "print/card.h"
#include "print/request.h"
#include "print/save.h"
#include "tg_stream.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

enum { WRONG = WG_CARD_NO_MEMORY + 1 };
static const char *const answers[] = TG_PAGE_ANSWERS;
_Static_assert(TG_PAGE_ANSWERS_COUNT == WRONG + 1, "an answer for all there is to say");

static int fails(const char *what) {
    wg_log_error("sheets for the web app: %s: %s", what, strerror(errno));
    return -1;
}

/* The stream of the page that started this program, or -1. core.link answers the page once the file ready has our number. */
static int page(const char *run) {
    char ready[TGC_PATH_MAX], stream[TGC_PATH_MAX];
    const int listening = tg_stream_listen(WG_APP);
    if (listening < 0) return fails("cannot offer a stream");
    if (tgc_write_long(tgc_join(ready, sizeof ready, run, TG_FILE_APP_READY), getpid()) < 0) return fails("cannot say that it is ready");
    const int fd = tg_stream_accept(listening, TG_PAGE_WAIT_MS);
    if (fd < 0) return fails("no page came");
    unlink(ready);
    if (tg_stream_path(WG_APP, stream, sizeof stream) == 0) unlink(stream);
    return fd;
}

/* One line of the page, without its end. 0, or -1: it is gone, too slow, or says more than there can be. */
static int hear(int fd, char *text, size_t max) {
    struct pollfd p = { fd, POLLIN, 0 };
    for (size_t n = 0; poll(&p, 1, TG_PAGE_WAIT_MS) > 0;) {
        const ssize_t got = recv(fd, text + n, max - 1 - n, 0);
        if (got <= 0) break;
        n += (size_t)got;
        text[n] = 0;
        char *end = strchr(text, '\n');
        if (end) { *end = 0; return 0; }
    }
    return -1;
}

static void say(int fd, int did, const char *file) {
    char line[64];
    const int n = snprintf(line, sizeof line, did == WG_CARD_SAVED ? "%s %s\n" : "%s\n", answers[did], file);
    (did == WG_CARD_SAVED ? wg_log_info : wg_log_warning)("sheets for the web app: %.*s", n - 1, line);
    send(fd, line, (size_t)n, MSG_NOSIGNAL);
}

int main(void) {
    static char text[WG_REQUEST_MAX];
    static wg_course course;
    char file[WG_SHEETS_NAME] = "";
    const char *run = getenv("TG_RUN_DIR");
    int paper;
    if (!run) {
        wg_log_error("no TG_RUN_DIR: start it from the web app");
        return 1;
    }
    const int fd = page(run);
    if (fd < 0) return 1;
    if (hear(fd, text, sizeof text) < 0) {
        wg_log_warning("sheets for the web app: the page went away");
        return 1;
    }
    say(fd, wg_request_read(text, &course, &paper) < 0 ? WRONG : wg_sheets_save(&course, paper, file), file);
    close(fd);
    return 0;
}
