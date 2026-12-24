/* Declarations of Security calls that the public SDK does not list. SPDX-License-Identifier: BSD-2-Clause */
#pragma once
#include <Security/SecKey.h>
typedef int SecECNamedCurve;
SecECNamedCurve SecECKeyGetNamedCurve(SecKeyRef);
CFDataRef SecECKeyCopyPublicBits(SecKeyRef);
