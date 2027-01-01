/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/cc.h>
/* callers allocate mode->size bytes for a context; what follows the functions is private */
struct ccmode_cbc {
	size_t size, block_size;
	int (*init)(const struct ccmode_cbc *, void *, size_t, const void *);
	int (*cbc)(const void *, void *, size_t, const void *, void *);
};
struct ccmode_gcm {
	size_t size;
	int encdec;
	size_t block_size;
};
typedef struct { uint64_t w[2]; } cccbc_ctx __attribute__((aligned(16)));
typedef struct { uint64_t w[2]; } cccbc_iv __attribute__((aligned(16)));
typedef struct { uint64_t w[2]; } ccgcm_ctx __attribute__((aligned(16)));

int cccbc_init(const struct ccmode_cbc *, void *ctx, size_t key_len, const void *key);
int cccbc_set_iv(const struct ccmode_cbc *, void *iv, const void *data);
int cccbc_update(const struct ccmode_cbc *, void *ctx, void *iv, size_t nblocks, const void *in, void *out);

int ccgcm_init_with_iv(const struct ccmode_gcm *, void *ctx, size_t key_len, const void *key, const void *iv);
int ccgcm_gmac(const struct ccmode_gcm *, void *ctx, size_t len, const void *data);
int ccgcm_update(const struct ccmode_gcm *, void *ctx, size_t len, const void *in, void *out);
int ccgcm_finalize(const struct ccmode_gcm *, void *ctx, size_t tag_len, void *tag);
int ccgcm_reset(const struct ccmode_gcm *, void *ctx);
int ccgcm_inc_iv(const struct ccmode_gcm *, void *ctx, void *iv);
#define ccgcm_ctx_clear(size, ctx) cc_clear((size), (ctx))
