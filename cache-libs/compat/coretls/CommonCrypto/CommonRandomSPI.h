/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/ccrng.h>
struct ccrng_state *ccDRBGGetRngState(void);
