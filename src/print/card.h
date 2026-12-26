/*
 * card.h — a file for the user on the microSD card.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_CARD_H
#define WHOOPGATES_CARD_H

#include <stddef.h>

enum { WG_CARD_SAVED, WG_CARD_NONE, WG_CARD_FULL, WG_CARD_FAILED, WG_CARD_NO_MEMORY };       /* the last one: for the file */

/* Writes the file into the sheets' folder on the card mounted at card, over the one of that name. Whatever
 * the answer, the card holds the whole new file or what was there before. */
int wg_card_save(const char *card, const char *name, const char *bytes, size_t n);

#endif
