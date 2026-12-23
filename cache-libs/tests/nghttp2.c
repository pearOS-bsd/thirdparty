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
	return 0;
}
