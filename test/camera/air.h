/*
 * air.h — a camera's picture as the goggles have it after analog video: NTSC over FM with noise, received
 * by the Analog FPV mod's own channel filter and decoder.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TEST_AIR_H
#define WHOOPGATES_TEST_AIR_H

#include "picture.h"

#define AIR_LINES 240           /* of an NTSC field: the camera's picture has that many */

/* n fields in a row, each a picture 640 wide. cnr: carrier over noise, dB, in the receiver's 15.36 MHz. */
void air_fields(const picture *camera, double cnr, picture *fields, int n);

#endif
