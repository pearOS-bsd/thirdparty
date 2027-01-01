/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/ccrng.h>
/* a curve begins with its prime field {n, bitlen, ...}; a key is {curve, pad, x[n], y[n], z[n]} and, private, k[n] */
struct cczp { cc_size n; size_t bitlen; const void *funcs; cc_unit ccn[]; };
typedef const struct cczp *ccec_const_cp_t;
struct ccec_key { ccec_const_cp_t cp; uint64_t pad; cc_unit ccn[]; };
typedef struct ccec_key *ccec_full_ctx_t, *ccec_pub_ctx_t;
#define ccec_ctx_pub(k) (k)
#define ccec_ctx_cp(k) ((k)->cp)
#define ccec_ccn_size(cp) ccn_sizeof_n((cp)->n)
#define ccec_pub_ctx_size(nbytes) (sizeof(struct ccec_key) + 3 * (nbytes))
#define ccec_full_ctx_size(nbytes) (sizeof(struct ccec_key) + 4 * (nbytes))
#define ccec_export_pub_size(k) (1 + 2 * (((k)->cp->bitlen + 7) / 8))
ccec_const_cp_t ccec_cp_256(void), ccec_cp_384(void), ccec_cp_521(void);
int ccec_generate_key(ccec_const_cp_t, struct ccrng_state *, ccec_full_ctx_t);
int ccec_import_pub(ccec_const_cp_t, size_t len, const uint8_t *data, ccec_pub_ctx_t);
int ccec_export_pub(ccec_pub_ctx_t, void *out);
int ccec_verify(ccec_pub_ctx_t, size_t digest_len, const uint8_t *digest, size_t sig_len, const uint8_t *sig, bool *valid);
int ccecdh_compute_shared_secret(ccec_full_ctx_t, ccec_pub_ctx_t, size_t *len, uint8_t *out, struct ccrng_state *);
