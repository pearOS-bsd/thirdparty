/* Declarations of Security calls that the public SDK does not list. SPDX-License-Identifier: BSD-2-Clause */
#pragma once
#include <Security/SecTrust.h>
OSStatus SecTrustSetOCSPResponse(SecTrustRef, CFTypeRef);
OSStatus SecTrustSetSignedCertificateTimestamps(SecTrustRef, CFArrayRef);
