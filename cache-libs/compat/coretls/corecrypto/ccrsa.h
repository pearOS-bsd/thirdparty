/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/ccdigest.h>
#include <corecrypto/ccrng.h>
/* public key: {n, bitlen, funcs, N[n], -N^-1, R^2 mod N}, e[n] */
struct ccrsa_key { cc_size n; size_t bitlen; const void *funcs; cc_unit ccn[]; };
typedef struct ccrsa_key *ccrsa_pub_ctx_t, *ccrsa_full_ctx_t;
#define ccrsa_ctx_n(k) ((k)->n)
#define ccrsa_ctx_m(k) ((k)->ccn)
#define ccrsa_ctx_e(k) ((k)->ccn + 1 + 2 * (k)->n)
#define ccrsa_pub_ctx_size(nbytes) (sizeof(struct ccrsa_key) + 3 * (nbytes) + 2 * sizeof(cc_unit))
int ccrsa_init_pub(ccrsa_pub_ctx_t, const cc_unit *modulus, const cc_unit *e);
int ccrsa_pub_crypt(ccrsa_pub_ctx_t, cc_unit *out, const cc_unit *in);
int ccrsa_verify_pkcs1v15(ccrsa_pub_ctx_t, const uint8_t *oid, size_t digest_len, const uint8_t *digest, size_t sig_len, const uint8_t *sig, bool *valid);
