/*
 * noise.h — random numbers for the simulated pictures and signals, the same ones for the same seed.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TEST_NOISE_H
#define WHOOPGATES_TEST_NOISE_H

/* Evenly distributed between 0 and 1, neither of them included; moves the seed on. */
double uniform(unsigned *seed);

/* Normally distributed, mean 0, deviation 1 (Box-Muller); moves the seed on. */
double gauss(unsigned *seed);

#endif
