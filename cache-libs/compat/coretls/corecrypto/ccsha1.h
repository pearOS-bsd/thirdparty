/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/ccdigest.h>
#define CCSHA1_OUTPUT_SIZE 20
#define CCSHA1_STATE_SIZE 20
#define CCSHA1_BLOCK_SIZE 64
const struct ccdigest_info *ccsha1_di(void);
#define ccoid_sha1 ((const unsigned char *)"\x06\x05\x2b\x0e\x03\x02\x1a")
