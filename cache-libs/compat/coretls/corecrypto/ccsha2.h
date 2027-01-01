/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/ccdigest.h>
#define CCSHA256_OUTPUT_SIZE 32
#define CCSHA256_STATE_SIZE 32
#define CCSHA256_BLOCK_SIZE 64
#define CCSHA384_OUTPUT_SIZE 48
#define CCSHA512_OUTPUT_SIZE 64
#define CCSHA512_STATE_SIZE 64
#define CCSHA512_BLOCK_SIZE 128
const struct ccdigest_info *ccsha256_di(void), *ccsha384_di(void), *ccsha512_di(void);
/* DER of the object identifiers 2.16.840.1.101.3.4.2.{1,2,3} */
#define ccoid_sha256 ((const unsigned char *)"\x06\x09\x60\x86\x48\x01\x65\x03\x04\x02\x01")
#define ccoid_sha384 ((const unsigned char *)"\x06\x09\x60\x86\x48\x01\x65\x03\x04\x02\x02")
#define ccoid_sha512 ((const unsigned char *)"\x06\x09\x60\x86\x48\x01\x65\x03\x04\x02\x03")
