/*
 * request.h — the gates and the paper as the mod's page in the web app writes them (web/gates.ts): the paper's name, then each gate as
 * its places in wg_lists: "A4 0 1 2 3;0 0 4 1;".
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_REQUEST_H
#define WHOOPGATES_REQUEST_H

#include "course/course.h"

#define WG_REQUEST_MAX (16 + 12 * TG_GATE_MAX)          /* the longest there is, and more */

/* paper: a place in wg_papers. 0, or -1 when text is something else. */
int wg_request_read(const char *text, wg_course *c, int *paper);

#endif
