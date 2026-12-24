/* Declarations of Security calls that the public SDK does not list. SPDX-License-Identifier: BSD-2-Clause */
#pragma once
#include <Security/SecKey.h>
#include <Security/SecItem.h>
#include <Security/SecureTransport.h>
enum { kSecNullAlgorithmID = 0, kSecRSAAlgorithmID = 1, kSecDSAAlgorithmID = 2, kSecECDSAAlgorithmID = 3 };
CFIndex SecKeyGetAlgorithmId(SecKeyRef);
OSStatus SecKeyRawSign(SecKeyRef, SecPadding, const uint8_t *, size_t, uint8_t *, size_t *);
OSStatus SecKeyDecrypt(SecKeyRef, SecPadding, const uint8_t *, size_t, uint8_t *, size_t *);
