/* Android's, for this machine: android.c stands in for it. SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef WHOOPGATES_TEST_PROPERTIES_H
#define WHOOPGATES_TEST_PROPERTIES_H
#define PROP_VALUE_MAX 92
int __system_property_get(const char *name, char *value);
int __system_property_set(const char *name, const char *value);
#endif
