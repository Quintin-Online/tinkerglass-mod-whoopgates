/*
 * route.h — a race track: the markers of its gates in the order they are flown.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_ROUTE_H
#define WHOOPGATES_ROUTE_H

#include "tg_whoopgates_contract.h"

typedef struct { int n, number[TG_GATE_MAX]; } wg_route;

/* A marker's place, or -1. */
int wg_route_find(const wg_route *r, int number);

/* Flown through while the track is learned: a new gate comes after the others. 1: it was the first one again, so all are known. */
int wg_route_learn(wg_route *r, int number);

#endif
