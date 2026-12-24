/* Declarations of Security calls that the public SDK does not list. SPDX-License-Identifier: BSD-2-Clause */
#pragma once
#include <Security/SecCertificate.h>
const UInt8 *SecCertificateGetBytePtr(SecCertificateRef);
CFIndex SecCertificateGetLength(SecCertificateRef);
