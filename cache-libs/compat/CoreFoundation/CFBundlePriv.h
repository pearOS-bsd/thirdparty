/*
 * The private CFBundle calls libcups makes (CoreFoundation exports them).
 * SPDX-License-Identifier: BSD-2-Clause
 */
#include <CoreFoundation/CoreFoundation.h>

extern Boolean CFBundleGetLocalizationInfoForLocalization(CFStringRef localization, SInt32 *language, SInt32 *region,
    SInt32 *script, CFStringEncoding *encoding);
extern CFStringRef CFBundleCopyLocalizationForLocalizationInfo(SInt32 language, SInt32 region, SInt32 script,
    CFStringEncoding encoding);
extern CFDictionaryRef CFBundleCopyLocalizedStringTableForLocalization(CFBundleRef bundle, CFStringRef table,
    CFStringRef localization);
