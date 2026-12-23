#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <bzlib.h>
static unsigned long sum(const char *p, unsigned n) { unsigned long h = 5381; while (n--) h = h * 33 + (unsigned char)*p++; return h; }
int main(void) {
	static char in[150000], c[170000], d[150000];
	for (size_t i = 0; i < sizeof in; i++) in[i] = (char)((i * 13 + i / 77) % 97);
	printf("version %s\n", BZ2_bzlibVersion());
	for (int block = 1; block <= 9; block += 4) {
		unsigned cl = sizeof c, dl = sizeof d;
		int r = BZ2_bzBuffToBuffCompress(c, &cl, in, sizeof in, block, 0, 30);
		int u = BZ2_bzBuffToBuffDecompress(d, &dl, c, cl, 0, 0);
		printf("block %d %d %d size %u sum %lx same %d\n", block, r, u, cl, sum(c, cl), !memcmp(in, d, sizeof in));
	}
	BZFILE *b = BZ2_bzopen("cl-b.bz2", "wb"); BZ2_bzwrite(b, in, 30000); BZ2_bzclose(b);
	b = BZ2_bzopen("cl-b.bz2", "rb"); int n = BZ2_bzread(b, d, sizeof d); BZ2_bzclose(b);
	printf("file %d same %d\n", n, !memcmp(in, d, (size_t)n));
	unlink("cl-b.bz2");
	unsigned dl = sizeof d;
	printf("bad %d\n", BZ2_bzBuffToBuffDecompress(d, &dl, in, 100, 0, 0));
	return 0;
}
