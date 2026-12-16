/* SPDX-License-Identifier: BSD-2-Clause
 * The public SDK has no <os/feature_private.h>.  Declare the one call ICU
 * uses; Apple's libicucore imports the same symbol from libSystem. */
#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
extern bool _os_feature_enabled_impl(const char *domain, const char *feature);
#ifdef __cplusplus
}
#endif
#define os_feature_enabled(domain, feature) _os_feature_enabled_impl(#domain, #feature)
