/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef uint64_t cc_unit;
typedef size_t cc_size;

void cc_clear(size_t len, void *dst);
int cc_cmp_safe(size_t num, const void *a, const void *b);	/* 0: equal */

/* an array of `type`, large enough for `size` bytes */
#define cc_ctx_n(type, size) (((size) + sizeof(type) - 1) / sizeof(type))
#define cc_ctx_decl(type, size, name) type name[cc_ctx_n(type, size)]

#define ccn_nof_size(nbytes) (((nbytes) + sizeof(cc_unit) - 1) / sizeof(cc_unit))
#define ccn_sizeof_n(n) ((n) * sizeof(cc_unit))
size_t ccn_bitlen(cc_size n, const cc_unit *s);
int ccn_read_uint(cc_size n, cc_unit *r, size_t len, const uint8_t *data);
size_t ccn_write_uint_size(cc_size n, const cc_unit *s);
size_t ccn_write_uint_padded(cc_size n, const cc_unit *s, size_t out_size, uint8_t *out);
void ccn_write_uint(cc_size n, const cc_unit *s, size_t out_size, void *out);
void ccn_swap(cc_size n, cc_unit *s);
