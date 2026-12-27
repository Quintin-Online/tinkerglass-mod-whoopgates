/*
 * text.h — words over the video, white or in a colour, with a dark edge.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TEXT_H
#define WHOOPGATES_TEXT_H

#include "draw/letter.h"

/* The first character's left edge at l's x, the others beside it. */
void wg_text_draw(const wg_canvas *c, wg_box within, const char *text, wg_letter l);

int wg_text_width(const char *text, int high);

#endif
