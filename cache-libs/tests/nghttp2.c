/* The SDK has no nghttp2 headers: HPACK through the stable API. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef struct { int age; int proto_version; const char *version_str; const char *proto; } info_t;
typedef struct { uint8_t *name, *value; size_t namelen, valuelen; uint8_t flags; } nv_t;
extern info_t *nghttp2_version(int);
extern const char *nghttp2_strerror(int);
extern const char *nghttp2_http2_strerror(uint32_t);
extern int nghttp2_hd_deflate_new(void **, size_t);
extern long nghttp2_hd_deflate_hd(void *, uint8_t *, size_t, const nv_t *, size_t);
extern int nghttp2_hd_inflate_new(void **);
extern long nghttp2_hd_inflate_hd2(void *, nv_t *, int *, const uint8_t *, size_t, int);
extern int nghttp2_check_header_name(const uint8_t *, size_t);
/* two sessions joined in memory, with and without no_http_messaging / no_http_semantics */
typedef struct { size_t length; int32_t stream_id; uint8_t type, flags, reserved; } hd_t;
extern int nghttp2_option_new(void **), nghttp2_session_callbacks_new(void **);
extern void nghttp2_option_set_no_http_messaging(void *, int), nghttp2_option_set_no_http_semantics(void *, int);
extern void nghttp2_session_callbacks_set_on_frame_recv_callback(void *, int (*)(void *, const void *, void *));
extern void nghttp2_session_callbacks_set_on_header_callback(void *, int (*)(void *, const void *, const uint8_t *, size_t, const uint8_t *, size_t, uint8_t, void *));
extern int nghttp2_session_client_new2(void **, void *, void *, void *), nghttp2_session_server_new2(void **, void *, void *, void *);
extern int nghttp2_submit_settings(void *, uint8_t, const void *, size_t);
extern int32_t nghttp2_submit_headers(void *, uint8_t, int32_t, const void *, const nv_t *, size_t, void *);
extern long nghttp2_session_mem_send(void *, const uint8_t **), nghttp2_session_mem_recv(void *, const uint8_t *, size_t);
static int on_frame(void *s, const void *frame, void *who) {
	const hd_t *h = frame;
	(void)s;
	printf("%s got type %d flags %d stream %d", (const char *)who, h->type, h->flags, h->stream_id);
	if (h->type == 1) printf(" cat %d", *(const int *)((const char *)frame + 52));
	printf("\n");
	return 0;
}
static int on_header(void *s, const void *f, const uint8_t *n, size_t nl, const uint8_t *v, size_t vl, uint8_t fl, void *who) {
	(void)s; (void)f; (void)fl;
	printf("%s header %.*s: %.*s\n", (const char *)who, (int)nl, n, (int)vl, v);
	return 0;
}
static void pump(void *a, void *b) {
	for (int round = 0; round < 4; round++) {
		void *from = round & 1 ? b : a, *to = round & 1 ? a : b;
		const uint8_t *p; long n;
		while ((n = nghttp2_session_mem_send(from, &p)) > 0)
			if (nghttp2_session_mem_recv(to, p, (size_t)n) != n) { printf("recv failed\n"); return; }
	}
}
static void talk(int messaging, int semantics) {
	void *opt, *cb, *c, *s;
	nghttp2_option_new(&opt);
	nghttp2_option_set_no_http_messaging(opt, messaging);
	nghttp2_option_set_no_http_semantics(opt, semantics);
	nghttp2_session_callbacks_new(&cb);
	nghttp2_session_callbacks_set_on_frame_recv_callback(cb, on_frame);
	nghttp2_session_callbacks_set_on_header_callback(cb, on_header);
	nghttp2_session_client_new2(&c, cb, "client", opt);
	nghttp2_session_server_new2(&s, cb, "server", opt);
	nghttp2_submit_settings(c, 0, 0, 0);
	nghttp2_submit_settings(s, 0, 0, 0);
	pump(c, s);
	nv_t a[] = { { (uint8_t *)"x-ask", (uint8_t *)"1", 5, 1, 0 } }, b[] = { { (uint8_t *)"x-answer", (uint8_t *)"2", 8, 1, 0 } };
	int32_t id = nghttp2_submit_headers(s, 0, -1, 0, a, 1, 0);
	printf("mode %d %d: server opens %d\n", messaging, semantics, id);
	pump(s, c);
	if (id > 0) {
		printf("client answers %d\n", nghttp2_submit_headers(c, 1, id, 0, b, 1, 0));
		pump(c, s);
	}
	printf("client opens %d\n", nghttp2_submit_headers(c, 1, -1, 0, a, 1, 0));
	pump(c, s);
}

int main(void) {
	info_t *v = nghttp2_version(0);
	printf("version %s %s\n", v->version_str, v->proto);
	for (int i = 0; i > -12; i--) printf("%s\n", nghttp2_strerror(i - 500));
	for (int i = 0; i < 14; i++) printf("%s\n", nghttp2_http2_strerror((uint32_t)i));
	nv_t h[] = { { (uint8_t *)":method", (uint8_t *)"GET", 7, 3, 0 }, { (uint8_t *)":path", (uint8_t *)"/index.html?q=1", 5, 15, 0 }, { (uint8_t *)"x-pear", (uint8_t *)"some value some value", 6, 21, 0 } };
	void *d, *in; nghttp2_hd_deflate_new(&d, 4096); nghttp2_hd_inflate_new(&in);
	for (int round = 0; round < 2; round++) {
		uint8_t buf[512]; long n = nghttp2_hd_deflate_hd(d, buf, sizeof buf, h, 3);
		printf("block %ld ", n); for (long i = 0; i < n; i++) printf("%02x", buf[i]); printf("\n");
		long off = 0;
		while (off < n) {
			nv_t o; int fl = 0; long r = nghttp2_hd_inflate_hd2(in, &o, &fl, buf + off, (size_t)(n - off), 1);
			if (r < 0) break;
			off += r;
			if (fl & 2) printf("%.*s: %.*s\n", (int)o.namelen, o.name, (int)o.valuelen, o.value);
			if (fl & 1) break;
		}
	}
	printf("check %d %d\n", nghttp2_check_header_name((const uint8_t *)"ok-name", 7), nghttp2_check_header_name((const uint8_t *)"Bad Name", 8));
	talk(0, 0); talk(1, 0); talk(0, 1); talk(1, 1);
	return 0;
}
