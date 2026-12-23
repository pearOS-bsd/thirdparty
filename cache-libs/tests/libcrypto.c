/* The SDK has no LibreSSL headers: the library is opened by its path and the calls declared here. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dlfcn.h>
static void *h, *s;
#define GET(type, name) type = (__typeof__(name))dlsym(h, #name); if (!name) { printf("no " #name "\n"); exit(1); }
static void *need(void *lib, const char *n) { void *p = dlsym(lib, n); if (!p) { printf("no %s\n", n); exit(1); } return p; }
static void hex(const unsigned char *p, size_t n) { while (n--) printf("%02x", *p++); printf("\n"); }
int main(void) {
	h = dlopen("/usr/lib/libcrypto.46.dylib", RTLD_NOW);
	s = dlopen("/usr/lib/libssl.48.dylib", RTLD_NOW);
	if (!h || !s) { printf("%s\n", dlerror()); return 1; }
	const char *(*version)(int) = need(h, "SSLeay_version");
	printf("%s\n", version(0));
	const unsigned char data[] = "pearOS compares its library with Apple's, byte for byte.";
	unsigned char out[128];
	const char *digests[] = { "SHA1", "SHA256", "SHA384", "SHA512", "MD5", "RIPEMD160", "SHA224", "SM3" };
	void *(*by_name)(const char *) = need(h, "EVP_get_digestbyname");
	int (*digest)(const void *, size_t, unsigned char *, unsigned int *, const void *, void *) = need(h, "EVP_Digest");
	void *(*hmac)(const void *, const void *, int, const unsigned char *, size_t, unsigned char *, unsigned int *) = need(h, "HMAC");
	void (*add_all)(void) = need(h, "OPENSSL_add_all_algorithms_noconf");
	add_all();
	for (int i = 0; i < 8; i++) {
		void *md = by_name(digests[i]); unsigned int n = 0;
		if (!md) { printf("%s absent\n", digests[i]); continue; }
		digest(data, sizeof data, out, &n, md, NULL); printf("%s ", digests[i]); hex(out, n);
		hmac(md, "key", 3, data, sizeof data, out, &n); hex(out, n);
	}
	const char *ciphers[] = { "aes-128-cbc", "aes-256-gcm", "aes-192-ctr", "des-ede3-cbc", "chacha20", "camellia-256-cbc", "bf-cbc" };
	void *(*cipher)(const char *) = need(h, "EVP_get_cipherbyname");
	void *(*ctx_new)(void) = need(h, "EVP_CIPHER_CTX_new");
	int (*init)(void *, const void *, void *, const unsigned char *, const unsigned char *) = need(h, "EVP_EncryptInit_ex");
	int (*update)(void *, unsigned char *, int *, const unsigned char *, int) = need(h, "EVP_EncryptUpdate");
	int (*final)(void *, unsigned char *, int *) = need(h, "EVP_EncryptFinal_ex");
	unsigned char key[32], iv[16];
	for (int i = 0; i < 32; i++) key[i] = (unsigned char)i;
	for (int i = 0; i < 16; i++) iv[i] = (unsigned char)(i * 3);
	for (int i = 0; i < 7; i++) {
		void *c = cipher(ciphers[i]), *x = ctx_new(); int a = 0, b = 0;
		if (!c) { printf("%s absent\n", ciphers[i]); continue; }
		init(x, c, NULL, key, iv); update(x, out, &a, data, sizeof data); final(x, out + a, &b);
		printf("%s ", ciphers[i]); hex(out, (size_t)(a + b));
	}
	void *(*bn_new)(void) = need(h, "BN_new"), *(*bnctx)(void) = need(h, "BN_CTX_new");
	int (*dec2bn)(void **, const char *) = need(h, "BN_dec2bn");
	int (*modexp)(void *, const void *, const void *, const void *, void *) = need(h, "BN_mod_exp");
	char *(*bn2dec)(const void *) = need(h, "BN_bn2dec");
	void *a = NULL, *e = NULL, *m = NULL, *r = bn_new();
	dec2bn(&a, "123456789012345678901234567890"); dec2bn(&e, "65537"); dec2bn(&m, "340282366920938463463374607431768211457");
	modexp(r, a, e, m, bnctx()); printf("modexp %s\n", bn2dec(r));
	const void *(*method)(void) = need(s, "TLS_client_method");
	void *(*sslctx)(const void *) = need(s, "SSL_CTX_new");
	void *(*sslnew)(void *) = need(s, "SSL_new");
	int (*setc)(void *, const char *) = need(s, "SSL_CTX_set_cipher_list");
	const char *(*cname)(const void *, int) = need(s, "SSL_get_cipher_list");
	void *ctx = sslctx(method());
	printf("set %d\n", setc(ctx, "HIGH:!aNULL"));
	void *ssl = sslnew(ctx);
	for (int i = 0; i < 100 && cname(ssl, i); i++) printf("%s ", cname(ssl, i));
	printf("\n");
	return 0;
}
