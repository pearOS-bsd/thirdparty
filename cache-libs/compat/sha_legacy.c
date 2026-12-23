/*
 * Apple's libcrypto exports SHA256_Init_legacy and SHA256_Transform_legacy beside the
 * usual names: LibreSSL's own SHA-256.
 * SPDX-License-Identifier: BSD-2-Clause
 */
#include <openssl/sha.h>

int SHA256_Init_legacy(SHA256_CTX *c);
void SHA256_Transform_legacy(SHA256_CTX *c, const unsigned char *data);

int
SHA256_Init_legacy(SHA256_CTX *c)
{
	return SHA256_Init(c);
}

void
SHA256_Transform_legacy(SHA256_CTX *c, const unsigned char *data)
{
	SHA256_Transform(c, data);
}
