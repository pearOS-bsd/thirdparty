/*
 * libcoretls: a client and a server of the same library talk through memory.  Printed: the
 * handshake messages, what was negotiated, application data, alerts and error codes.
 * The ECDSA cases fail on both: this build of coreTLS has no ECDSA server (SSL_ECDSA_SERVER 0).
 * Certificates and keys are the test ones of Apple's coreTLS sources (tls_test/test-certs).
 * SPDX-License-Identifier: BSD-2-Clause
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Security/Security.h>
#include <Security/SecureTransport.h>
#include <tls_handshake.h>
#include <tls_record.h>
#include <tls_cache.h>
#include "Server1_Cert_rsa_rsa.h"
#include "Server1_Key_rsa.h"
#include "eccert.h"
#include "eckey.h"

#define FN(h, n) __typeof__(&n) p_##n = (__typeof__(&n))dlsym(h, #n)
#define LIST(X) X(tls_handshake_create) X(tls_handshake_destroy) X(tls_handshake_set_callbacks) X(tls_handshake_process) \
	X(tls_handshake_continue) X(tls_handshake_negotiate) X(tls_handshake_close) X(tls_handshake_set_ciphersuites) \
	X(tls_handshake_set_min_protocol_version) X(tls_handshake_set_max_protocol_version) X(tls_handshake_set_identity) \
	X(tls_handshake_set_peer_trust) X(tls_handshake_set_alpn_data) X(tls_handshake_get_peer_alpn_data) \
	X(tls_handshake_set_peer_hostname) X(tls_handshake_get_sni_hostname) X(tls_handshake_set_config) X(tls_handshake_set_resumption) \
	X(tls_handshake_get_negotiated_protocol_version) X(tls_handshake_get_negotiated_cipherspec) X(tls_handshake_get_negotiated_curve) \
	X(tls_handshake_get_master_secret) X(tls_handshake_get_peer_certificates) X(tls_handshake_get_negotiated_ems) \
	X(tls_handshake_get_session_match) X(tls_private_key_rsa_create) X(tls_private_key_ecdsa_create) \
	X(tls_record_create) X(tls_record_destroy) X(tls_record_parse_header) X(tls_record_get_header_size) \
	X(tls_record_encrypted_size) X(tls_record_encrypt) X(tls_record_decrypted_size) X(tls_record_decrypt) \
	X(tls_record_init_pending_ciphers) X(tls_record_advance_write_cipher) X(tls_record_advance_read_cipher) \
	X(tls_record_rollback_write_cipher) X(tls_record_set_protocol_version) X(tls_record_set_record_splitting) \
	X(tls_cache_create) X(tls_cache_destroy) X(tls_cache_save_session_data) X(tls_cache_load_session_data) \
	X(tls_cache_delete_session_data)
#define DECL(n) static __typeof__(&n) p_##n;
LIST(DECL)

static struct peer {
	const char *name;
	tls_handshake_t h;
	tls_record_t r;
	struct peer *other;
	unsigned char in[1 << 17];
	size_t inlen;
	int ready_w, ready_r;
	tls_cache_t cache;
} C, S;

static void check(const char *what, int err) { if (err) printf("%s error %d\n", what, err); }

static int send_record(struct peer *p, const void *data, size_t len, uint8_t type) {
	tls_buffer in = { len, (uint8_t *)data };
	tls_buffer out = { p_tls_record_encrypted_size(p->r, type, len), NULL };
	out.data = malloc(out.length);
	int err = p_tls_record_encrypt(p->r, in, type, &out);
	if (!err) {
		memcpy(p->other->in + p->other->inlen, out.data, out.length);
		p->other->inlen += out.length;
	} else printf("%s encrypt error %d\n", p->name, err);
	free(out.data);
	return err;
}
static int cb_write(tls_handshake_ctx_t ctx, const tls_buffer data, uint8_t type) { return send_record(ctx, data.data, data.length, type); }
static int (*p_set_peer_pubkey)(tls_handshake_t);
static int cb_message(tls_handshake_ctx_t ctx, tls_handshake_message_t m) {
	struct peer *p = ctx;
	printf("%s got message %d\n", p->name, (int)m);
	/* as SecureTransport does on the client: give coreTLS the key of the certificate */
	if (p == &C && m == tls_handshake_message_certificate) {
		check("set_peer_pubkey", p_set_peer_pubkey(p->h));
		p_tls_handshake_set_peer_trust(p->h, tls_handshake_trust_ok);
	}
	return 0;
}
static void cb_ready(tls_handshake_ctx_t ctx, bool write, bool ready) {
	struct peer *p = ctx;
	printf("%s ready %s %d\n", p->name, write ? "write" : "read", ready);
	if (write) p->ready_w = ready; else p->ready_r = ready;
}
static int cb_timer(tls_handshake_ctx_t ctx, int attempt) { return 0; }
static int cb_save(tls_handshake_ctx_t ctx, tls_buffer key, tls_buffer data) {
	struct peer *p = ctx;
	printf("%s save session\n", p->name);
	return p_tls_cache_save_session_data(p->cache, &key, &data, 0);
}
static int cb_load(tls_handshake_ctx_t ctx, tls_buffer key, tls_buffer *data) {
	struct peer *p = ctx;
	int err = p_tls_cache_load_session_data(p->cache, &key, data);
	printf("%s load session %s\n", p->name, err ? "none" : "found");
	return err;
}
static int cb_delete(tls_handshake_ctx_t ctx, tls_buffer key) { struct peer *p = ctx; return p_tls_cache_delete_session_data(p->cache, &key); }
static int cb_delete_all(tls_handshake_ctx_t ctx) { return 0; }
static int cb_init(tls_handshake_ctx_t ctx, uint16_t cipher, bool server, tls_buffer key) { struct peer *p = ctx; return p_tls_record_init_pending_ciphers(p->r, cipher, server, key); }
static int cb_advw(tls_handshake_ctx_t ctx) { struct peer *p = ctx; return p_tls_record_advance_write_cipher(p->r); }
static int cb_rollw(tls_handshake_ctx_t ctx) { struct peer *p = ctx; return p_tls_record_rollback_write_cipher(p->r); }
static int cb_advr(tls_handshake_ctx_t ctx) { struct peer *p = ctx; return p_tls_record_advance_read_cipher(p->r); }
static int cb_version(tls_handshake_ctx_t ctx, tls_protocol_version v) { struct peer *p = ctx; return p_tls_record_set_protocol_version(p->r, v); }
static int cb_split(tls_handshake_ctx_t ctx, bool on) { struct peer *p = ctx; return p_tls_record_set_record_splitting(p->r, on); }
static tls_handshake_callbacks_t callbacks = { cb_write, cb_message, cb_ready, cb_timer, cb_save, cb_load, cb_delete, cb_delete_all, cb_init, cb_advw, cb_rollw, cb_advr, cb_version, cb_split };

/* the server's private key, as Security.framework holds it */
static int sign_with(SecKeyRef key, SecKeyAlgorithm alg, const uint8_t *in, size_t len, uint8_t *sig, size_t *siglen) {
	CFDataRef d = CFDataCreate(NULL, in, len);
	CFDataRef s = SecKeyCreateSignature(key, alg, d, NULL);
	CFRelease(d);
	if (!s || (size_t)CFDataGetLength(s) > *siglen) return -1;
	*siglen = CFDataGetLength(s);
	memcpy(sig, CFDataGetBytePtr(s), *siglen);
	CFRelease(s);
	return 0;
}
static int rsa_sign(tls_private_key_ctx_t ctx, tls_hash_algorithm hash, const uint8_t *in, size_t len, uint8_t *sig, size_t *siglen) {
	SecKeyAlgorithm alg = kSecKeyAlgorithmRSASignatureDigestPKCS1v15Raw;
	if (hash == tls_hash_algorithm_SHA1) alg = kSecKeyAlgorithmRSASignatureDigestPKCS1v15SHA1;
	if (hash == tls_hash_algorithm_SHA256) alg = kSecKeyAlgorithmRSASignatureDigestPKCS1v15SHA256;
	if (hash == tls_hash_algorithm_SHA384) alg = kSecKeyAlgorithmRSASignatureDigestPKCS1v15SHA384;
	if (hash == tls_hash_algorithm_SHA512) alg = kSecKeyAlgorithmRSASignatureDigestPKCS1v15SHA512;
	printf("server signs with hash %d\n", (int)hash);
	return sign_with((SecKeyRef)ctx, alg, in, len, sig, siglen);
}
static int rsa_decrypt(tls_private_key_ctx_t ctx, const uint8_t *in, size_t len, uint8_t *out, size_t *outlen) {
	CFDataRef d = CFDataCreate(NULL, in, len);
	CFDataRef p = SecKeyCreateDecryptedData((SecKeyRef)ctx, kSecKeyAlgorithmRSAEncryptionPKCS1, d, NULL);
	CFRelease(d);
	if (!p || (size_t)CFDataGetLength(p) > *outlen) return -1;
	*outlen = CFDataGetLength(p);
	memcpy(out, CFDataGetBytePtr(p), *outlen);
	CFRelease(p);
	printf("server decrypts %zu bytes\n", *outlen);
	return 0;
}
static int ec_sign(tls_private_key_ctx_t ctx, const uint8_t *in, size_t len, uint8_t *sig, size_t *siglen) {
	SecKeyAlgorithm alg = len == 20 ? kSecKeyAlgorithmECDSASignatureDigestX962SHA1 : len == 32 ? kSecKeyAlgorithmECDSASignatureDigestX962SHA256 :
		len == 48 ? kSecKeyAlgorithmECDSASignatureDigestX962SHA384 : kSecKeyAlgorithmECDSASignatureDigestX962SHA512;
	printf("server signs %zu byte digest with ECDSA\n", len);
	return sign_with((SecKeyRef)ctx, alg, in, len, sig, siglen);
}
static SecKeyRef private_key(CFStringRef type, const void *bytes, size_t len) {
	const void *k[] = { kSecAttrKeyType, kSecAttrKeyClass }, *v[] = { type, kSecAttrKeyClassPrivate };
	CFDictionaryRef attrs = CFDictionaryCreate(NULL, k, v, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	CFDataRef d = CFDataCreate(NULL, bytes, len);
	SecKeyRef key = SecKeyCreateWithData(d, attrs, NULL);
	CFRelease(d); CFRelease(attrs);
	if (!key) printf("no private key\n");
	return key;
}

/* take one record out of p's inbox; 0: nothing complete */
static int step(struct peer *p, int *failed) {
	size_t hl = p_tls_record_get_header_size(p->r), len;
	uint8_t type;
	if (p->inlen < hl) return 0;
	tls_buffer head = { hl, p->in };
	int err = p_tls_record_parse_header(p->r, head, &len, &type);
	if (err) { printf("%s header error %d\n", p->name, err); *failed = 1; return 0; }
	if (p->inlen < hl + len) return 0;
	tls_buffer in = { hl + len, malloc(hl + len) };
	memcpy(in.data, p->in, hl + len);
	memmove(p->in, p->in + hl + len, p->inlen - hl - len);
	p->inlen -= hl + len;
	tls_buffer out = { p_tls_record_decrypted_size(p->r, hl + len), NULL };
	out.data = malloc(out.length + 1);
	err = p_tls_record_decrypt(p->r, in, &out, &type);
	if (err) { printf("%s decrypt error %d\n", p->name, err); *failed = 1; }
	else if (type == 23) printf("%s received data \"%.*s\"\n", p->name, (int)out.length, (char *)out.data);
	else {
		err = p_tls_handshake_process(p->h, out, type);
		/* the client is asked to trust the certificate, then goes on */
		while (err == -9841 || err == -9842) {
			printf("%s peer authentication %d\n", p->name, err);
			err = p_tls_handshake_continue(p->h);
		}
		if (err) { printf("%s process type %d: %d\n", p->name, type, err); if (err != -9805) *failed = 1; }
	}
	free(in.data); free(out.data);
	return 1;
}
static void pump(void) {
	int failed = 0;
	for (int i = 0; i < 200 && !failed; i++) {
		int n = step(&S, &failed);
		n += step(&C, &failed);
		if (!n) break;
	}
}

static void peer_init(struct peer *p, const char *name, struct peer *other, bool server) {
	p->name = name; p->other = other; p->inlen = 0; p->ready_r = p->ready_w = 0;
	p->h = p_tls_handshake_create(false, server);
	p->r = p_tls_record_create(false, ccrng(NULL));
	check("set_callbacks", p_tls_handshake_set_callbacks(p->h, &callbacks, p));
}

struct cas { const char *name; uint16_t suite; int min, max, ec, tamper, again; };

static void run(const struct cas *c, SecKeyRef rsa, SecKeyRef ec, int round) {
	printf("--- %s%s\n", c->name, round ? " again" : "");
	peer_init(&C, "client", &S, false);
	peer_init(&S, "server", &C, true);
	SSLCertificate cert = { NULL, c->ec ? (tls_buffer){ sizeof eccert_der, eccert_der } : (tls_buffer){ sizeof Server1_Cert_rsa_rsa_der, Server1_Cert_rsa_rsa_der } };
	tls_private_key_t key = c->ec ? p_tls_private_key_ecdsa_create((void *)ec, 32, 23, ec_sign)
		: p_tls_private_key_rsa_create((void *)rsa, SecKeyGetBlockSize(rsa), rsa_sign, rsa_decrypt);
	check("set_identity", p_tls_handshake_set_identity(S.h, &cert, key));
	for (struct peer *p = &C; p; p = p == &C ? &S : NULL) {
		if (c->suite) check("set_ciphersuites", p_tls_handshake_set_ciphersuites(p->h, &c->suite, 1));
		check("min", p_tls_handshake_set_min_protocol_version(p->h, c->min));
		check("max", p_tls_handshake_set_max_protocol_version(p->h, c->max));
		check("resumption", p_tls_handshake_set_resumption(p->h, true));
	}
	uint8_t alpn[] = { 2, 'h', '2', 8, 'h', 't', 't', 'p', '/', '1', '.', '1' };
	tls_buffer ab = { sizeof alpn, alpn };
	check("alpn client", p_tls_handshake_set_alpn_data(C.h, ab));
	tls_buffer ab2 = { 3, alpn };
	check("alpn server", p_tls_handshake_set_alpn_data(S.h, ab2));
	check("hostname", p_tls_handshake_set_peer_hostname(C.h, "test.pearos.invalid", 19));
	tls_buffer peer = { strlen(c->name), (uint8_t *)c->name };
	check("client negotiate", p_tls_handshake_negotiate(C.h, &peer));
	pump();
	for (struct peer *p = &C; p; p = p == &C ? &S : NULL) {
		const tls_buffer *a = p_tls_handshake_get_peer_alpn_data(p->h), *sni = p_tls_handshake_get_sni_hostname(p->h);
		printf("%s version %04x suite %04x curve %d ready %d%d ems %d alpn %zu sni %zu\n", p->name,
			p_tls_handshake_get_negotiated_protocol_version(p->h), p_tls_handshake_get_negotiated_cipherspec(p->h),
			p_tls_handshake_get_negotiated_curve(p->h), p->ready_r, p->ready_w, p_tls_handshake_get_negotiated_ems(p->h),
			a ? a->length : 0, sni ? sni->length : 0);
		tls_buffer id = { 0, NULL };
		printf("%s resumed %d\n", p->name, p_tls_handshake_get_session_match(p->h, &id));
	}
	const uint8_t *m1 = p_tls_handshake_get_master_secret(C.h), *m2 = p_tls_handshake_get_master_secret(S.h);
	printf("same master secret %d\n", m1 && m2 && !memcmp(m1, m2, 48));
	if (C.ready_w && S.ready_w) {
		send_record(&C, "ping", 4, 23);
		pump();
		send_record(&S, "pong from the server, long enough to fill more than one cipher block", 67, 23);
		pump();
		if (c->tamper) {
			send_record(&C, "tampered", 8, 23);
			S.in[S.inlen - 1] ^= 1;
			pump();
		} else {
			check("close", p_tls_handshake_close(C.h));
			pump();
		}
	}
	for (struct peer *p = &C; p; p = p == &C ? &S : NULL) { p_tls_handshake_destroy(p->h); p_tls_record_destroy(p->r); }
}

int main(void) {
	setvbuf(stdout, NULL, _IOLBF, 0);
	void *h = dlopen("/usr/lib/libcoretls.dylib", RTLD_NOW), *cf = dlopen("/usr/lib/libcoretls_cfhelpers.dylib", RTLD_NOW);
	if (!h || !cf) { printf("%s\n", dlerror()); return 1; }
#define LOAD(n) p_##n = (__typeof__(&n))dlsym(h, #n); if (!p_##n) { printf("no " #n "\n"); return 1; }
	LIST(LOAD)
	p_set_peer_pubkey = (int (*)(tls_handshake_t))dlsym(cf, "tls_helper_set_peer_pubkey");
	SecKeyRef rsa = private_key(kSecAttrKeyTypeRSA, Server1_Key_rsa_der, sizeof Server1_Key_rsa_der);
	/* SEC1 DER of a P-256 key: the scalar at byte 7, the point in the last 65; Security wants point then scalar */
	uint8_t x963[97];
	memcpy(x963, eckey_der + sizeof eckey_der - 65, 65);
	memcpy(x963 + 65, eckey_der + 7, 32);
	SecKeyRef ec = private_key(kSecAttrKeyTypeECSECPrimeRandom, x963, sizeof x963);
	if (!rsa || !ec || !p_set_peer_pubkey) return 1;
	static const struct cas cases[] = {
		{ "default", 0, 0x301, 0x303, 0, 0, 1 },
		{ "ecdhe-rsa-aes128-gcm", 0xc02f, 0x303, 0x303, 0, 1, 0 },
		{ "ecdhe-rsa-aes256-gcm", 0xc030, 0x303, 0x303, 0, 0, 0 },
		{ "ecdhe-rsa-aes128-cbc-sha256", 0xc027, 0x303, 0x303, 0, 1, 0 },
		{ "ecdhe-rsa-aes256-cbc-sha384", 0xc028, 0x303, 0x303, 0, 0, 0 },
		{ "ecdhe-rsa-aes128-cbc-sha tls1.0", 0xc013, 0x301, 0x301, 0, 0, 0 },
		{ "ecdhe-rsa-aes256-cbc-sha tls1.1", 0xc014, 0x302, 0x302, 0, 0, 0 },
		{ "ecdhe-ecdsa-aes128-gcm", 0xc02b, 0x303, 0x303, 1, 0, 0 },
		{ "ecdhe-ecdsa-aes256-cbc-sha", 0xc00a, 0x301, 0x303, 1, 0, 0 },
		{ "rsa-aes128-gcm", 0x009c, 0x303, 0x303, 0, 0, 0 },
		{ "rsa-aes256-cbc-sha256", 0x003d, 0x303, 0x303, 0, 0, 0 },
		{ "rsa-3des", 0x000a, 0x301, 0x303, 0, 0, 0 },
		{ "dhe-rsa-aes128-gcm", 0x009e, 0x303, 0x303, 0, 0, 0 },
		{ "dhe-rsa-aes256-cbc-sha", 0x0039, 0x303, 0x303, 0, 0, 0 },
		{ "minimum above maximum", 0, 0x303, 0x303, 0, 0, 0 },
	};
	{	/* names that the published sources lack */
		int (*get)(tls_handshake_t) = (int (*)(tls_handshake_t))dlsym(h, "tls_handshake_get_session_warning");
		int (*set)(tls_handshake_t, int) = (int (*)(tls_handshake_t, int))dlsym(h, "tls_handshake_set_session_warning");
		tls_handshake_t (*mk)(bool, bool, const char *) = (tls_handshake_t (*)(bool, bool, const char *))dlsym(h, "tls_handshake_create_for_caller");
		if (!get || !set || !mk) { printf("no session warning calls\n"); return 1; }
		tls_handshake_t t = mk(false, false, "test");
		printf("warning %d", get(t));
		printf(" set %d", set(t, -10));
		printf(" then %d\n", get(t));
		p_tls_handshake_destroy(t);
	}
	for (unsigned i = 0; i < sizeof cases / sizeof *cases; i++) {
		struct cas c = cases[i];
		check("cache", (C.cache = p_tls_cache_create()) && (S.cache = p_tls_cache_create()) ? 0 : -1);
		if (!strcmp(c.name, "minimum above maximum")) c.max = 0x302, c.min = 0x303;
		run(&c, rsa, ec, 0);
		if (c.again) run(&c, rsa, ec, 1);
		p_tls_cache_destroy(C.cache);
		p_tls_cache_destroy(S.cache);
	}
	return 0;
}
