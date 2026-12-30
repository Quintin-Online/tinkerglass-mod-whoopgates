/*
 * gates.h — the Design gates screen without its drawing: the rows it shows and what each key does to the
 * gates. setup.c shows it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_GATES_H
#define WHOOPGATES_GATES_H

#include "course/course.h"
#include "tg_ui.h"

typedef struct {
    wg_course course;
    int open;                               /* the gate whose page is shown, or -1: the list */
    int sel;
    int n;                                  /* rows */
    tg_ui_item rows[TG_GATE_MAX + 2];
    char label[TG_GATE_MAX][24], value[TG_GATE_MAX + 1][64];
    char title[24];
    const char *note;                       /* what is to be put right, or "" */
} wg_gates;

/* what a key did; WG_CHANGED: the screen is another now; WG_GENERATE: show the Print gates screen; WG_BACK: back to
 * the console; WG_CLOSE: leave that too */
enum { WG_NOTHING, WG_CHANGED, WG_GENERATE, WG_BACK, WG_CLOSE };

void wg_gates_begin(wg_gates *g);               /* one gate */
int wg_gates_key(wg_gates *g, int key);         /* key: enum tg_ui_key */

#endif
