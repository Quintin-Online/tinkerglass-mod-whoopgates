// SPDX-License-Identifier: AGPL-3.0-or-later
#define _GNU_SOURCE
#include "noise.h"

#include <math.h>
#include <stdlib.h>

double uniform(unsigned *s) { return (rand_r(s) + 1.0) / (RAND_MAX + 2.0); }
double gauss(unsigned *s) { return sqrt(-2 * log(uniform(s))) * cos(2 * M_PI * uniform(s)); }
