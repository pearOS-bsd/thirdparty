/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/ccdigest.h>
#define CCMD5_OUTPUT_SIZE 16
#define CCMD5_STATE_SIZE 16
#define CCMD5_BLOCK_SIZE 64
const struct ccdigest_info *ccmd5_di(void);
