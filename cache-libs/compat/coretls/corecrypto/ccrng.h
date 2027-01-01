/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/cc.h>
struct ccrng_state { int (*generate)(struct ccrng_state *rng, size_t outlen, void *out); };
struct ccrng_state *ccrng(int *error);
#define ccrng_generate(rng, len, out) (((struct ccrng_state *)(rng))->generate((struct ccrng_state *)(rng), (len), (out)))
