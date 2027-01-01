/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/cc.h>
/* context: uint64 nbits | state[state_size] | data[block_size] | uint32 num */
struct ccdigest_info {
	size_t output_size, state_size, block_size, oid_size;
	const unsigned char *oid;
	const void *initial_state;
	void (*compress)(void *state, size_t nblocks, const void *data);
	void (*final)(const struct ccdigest_info *di, void *ctx, unsigned char *digest);
	uint64_t impl;
};
struct ccdigest_ctx { uint64_t word; };
struct ccdigest_state { uint64_t word; };
typedef struct ccdigest_ctx *ccdigest_ctx_t;

#define ccdigest_ctx_size(state, block) (8 + (state) + (block) + 4)
#define ccdigest_di_size(di) ccdigest_ctx_size((di)->state_size, (di)->block_size)
#define ccdigest_u32(s) ((uint32_t *)(void *)(s))
#define ccdigest_u64(s) ((uint64_t *)(void *)(s))
#define ccdigest_di_decl(di, name) struct ccdigest_ctx name[cc_ctx_n(struct ccdigest_ctx, ccdigest_di_size(di))]
#define ccdigest_di_clear(di, name) cc_clear(ccdigest_di_size(di), name)

void ccdigest_init(const struct ccdigest_info *di, void *ctx);
void ccdigest_update(const struct ccdigest_info *di, void *ctx, size_t len, const void *data);
#define ccdigest_final(di, ctx, digest) ((di)->final((di), (void *)(ctx), (unsigned char *)(digest)))
