/*
 * numbers_file.h — a file of whole numbers in the mod's data folder: a line with a blank between two.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_NUMBERS_FILE_H
#define WHOOPGATES_NUMBERS_FILE_H

/* How many there are, at most so many; 0: there is no such file; -1: it cannot be read, or has something else in it, less than 0 or too many. */
int wg_store_load(const char *folder, const char *name, int out[], int most);

/* At most TG_GATE_MAX. 0, or -1. It waits for the storage: not while gates are followed */
int wg_store_save(const char *folder, const char *name, const int numbers[], int n);

#endif
