/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/ccdh_gp.h>
#include <corecrypto/ccrng.h>
struct ccdh_key { ccdh_const_gp_t gp; uint64_t pad; cc_unit ccn[]; };
typedef struct ccdh_key *ccdh_full_ctx_t, *ccdh_pub_ctx_t;
#define ccdh_ccn_size(gp) ccn_sizeof_n(ccdh_gp_n(gp))
#define ccdh_ctx_gp(k) ((k)->gp)
#define ccdh_ctx_public(k) (k)
#define ccdh_full_ctx_size(nbytes) (sizeof(struct ccdh_key) + 2 * (nbytes))
#define ccdh_pub_ctx_decl_gp(gp, name) \
	uint64_t name##_words[(sizeof(struct ccdh_key) + ccdh_ccn_size(gp)) / 8]; \
	ccdh_pub_ctx_t name = (ccdh_pub_ctx_t)name##_words
int ccdh_generate_key(ccdh_const_gp_t, struct ccrng_state *, ccdh_full_ctx_t);
int ccdh_import_pub(ccdh_const_gp_t, size_t len, const uint8_t *data, ccdh_pub_ctx_t);
size_t ccdh_export_pub_size(ccdh_pub_ctx_t);
void ccdh_export_pub(ccdh_pub_ctx_t, void *out);
int ccdh_compute_shared_secret(ccdh_full_ctx_t, ccdh_pub_ctx_t, size_t *len, uint8_t *out, struct ccrng_state *);
