/*
 * number.h — a whole number from a text.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_NUMBER_H
#define WHOOPGATES_NUMBER_H

/* The one that comes next, blanks before it left out, from least to most; at goes on behind it. 0, or -1: there is none, or another one, and at stays. errno is not kept. */
int wg_number(const char **at, long long least, long long most, long long *out);

#endif
