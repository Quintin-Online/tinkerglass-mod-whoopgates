/*
 * tag.h — what an AprilTag of the gates' family (contract.json) looks like: 8 x 8 squares, the outer ones black.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TAG_H
#define WHOOPGATES_TAG_H

#define WG_TAG_CELLS 8

/* Whether that square of the upright AprilTag is black; row, column: from the top left, from 0 on. */
int wg_tag_black(int marker, int row, int column);

#endif
