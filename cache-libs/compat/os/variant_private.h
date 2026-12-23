/*
 * The one call of Apple's private <os/variant_private.h> that libarchive makes
 * (libsystem_darwin exports it).
 * SPDX-License-Identifier: BSD-2-Clause
 */
#include <stdbool.h>

extern bool os_variant_has_internal_content(const char *subsystem);
