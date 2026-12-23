#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <zlib.h>
int main(void) {
	static unsigned char in[200000], c[220000], d[200000];
	for (size_t i = 0; i < sizeof in; i++) in[i] = (unsigned char)((i * 7 + i / 300) % 251);
	printf("version %s flags %lx\n", zlibVersion(), zlibCompileFlags());
	for (int level = 0; level <= 9; level++) {
		uLongf cl = sizeof c, dl = sizeof d;
		int r = compress2(c, &cl, in, sizeof in, level);
		int u = uncompress(d, &dl, c, cl);
		printf("level %d %d %d size %lu crc %lx same %d\n", level, r, u, cl, crc32(0, c, (uInt)cl), !memcmp(in, d, sizeof in));
	}
	printf("crc32 %lx adler32 %lx bound %lu\n", crc32(0, in, sizeof in), adler32(1, in, sizeof in), compressBound(sizeof in));
	int windows[] = { -15, 15, 31 };
	for (int w = 0; w < 3; w++) {
		z_stream s = { 0 };
		deflateInit2(&s, 6, Z_DEFLATED, windows[w], 8, Z_DEFAULT_STRATEGY);
		s.next_in = in; s.avail_in = sizeof in; s.next_out = c; s.avail_out = sizeof c;
		int r = deflate(&s, Z_FINISH);
		printf("window %d deflate %d out %lu crc %lx\n", windows[w], r, s.total_out, crc32(0, c, (uInt)s.total_out));
		deflateEnd(&s);
		z_stream t = { 0 };
		inflateInit2(&t, windows[w]);
		t.next_in = c; t.avail_in = (uInt)s.total_out; t.next_out = d; t.avail_out = sizeof d;
		r = inflate(&t, Z_FINISH);
		printf("inflate %d %lu same %d\n", r, t.total_out, !memcmp(in, d, sizeof in));
		inflateEnd(&t);
	}
	gzFile g = gzopen("cl-z.gz", "wb9"); gzwrite(g, in, 50000); gzprintf(g, "tail %d\n", 42); gzclose(g);
	g = gzopen("cl-z.gz", "rb"); int n = gzread(g, d, sizeof d); gzclose(g);
	printf("gz %d crc %lx\n", n, crc32(0, d, (uInt)n));
	unlink("cl-z.gz");
	d[0] = 1;
	uLongf dl = sizeof d;
	printf("bad input %d %s\n", uncompress(d, &dl, in, 1000), zError(Z_DATA_ERROR));
	return 0;
}
