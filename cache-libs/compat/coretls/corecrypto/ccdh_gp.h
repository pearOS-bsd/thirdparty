/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/cc.h>
/* a group: the field of p {n, bitlen, funcs, p[n], ...}, g[n], q[n], l */
struct ccdh_gp { cc_size n; size_t bitlen; const void *funcs; cc_unit ccn[]; };
typedef struct ccdh_gp *ccdh_gp_t;
typedef const struct ccdh_gp *ccdh_const_gp_t;
#define CCDH_GP_N(gp) (((struct ccdh_gp *)(gp))->n)
cc_size ccdh_gp_n(ccdh_const_gp_t);
size_t ccdh_gp_size(size_t nbytes);
const cc_unit *ccdh_gp_prime(ccdh_const_gp_t), *ccdh_gp_g(ccdh_const_gp_t);
#define ccdh_gp_prime_bitlen(gp) ccn_bitlen(ccdh_gp_n(gp), ccdh_gp_prime(gp))
int ccdh_init_gp_from_bytes(struct ccdh_gp *, cc_size n, size_t plen, const uint8_t *p, size_t glen, const uint8_t *g, size_t qlen, const uint8_t *q, size_t l);
cc_size ccder_decode_dhparam_n(const uint8_t *der, const uint8_t *end);
const uint8_t *ccder_decode_dhparams(struct ccdh_gp *, const uint8_t *der, const uint8_t *end);
ccdh_const_gp_t ccdh_gp_rfc2409group02(void), ccdh_gp_rfc3526group05(void), ccdh_gp_rfc3526group14(void), ccdh_gp_rfc3526group15(void), ccdh_gp_rfc3526group16(void),
	ccdh_gp_rfc3526group17(void), ccdh_gp_rfc3526group18(void), ccdh_gp_rfc5114_MODP_2048_256(void);
