#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
typedef void *xar_t, *xar_file_t, *xar_iter_t;
extern xar_t xar_open(const char *, int32_t);
extern int xar_close(xar_t);
extern xar_file_t xar_add_frombuffer(xar_t, xar_file_t, const char *, char *, size_t);
extern int32_t xar_opt_set(xar_t, const char *, const char *);
extern xar_iter_t xar_iter_new(void);
extern xar_file_t xar_file_first(xar_t, xar_iter_t), xar_file_next(xar_iter_t);
extern int32_t xar_prop_get(xar_file_t, const char *, const char **);
extern int32_t xar_extract_tobuffersz(xar_t, xar_file_t, char **, size_t *);
int main(void) {
	static char data[5000];
	for (size_t i = 0; i < sizeof data; i++) data[i] = (char)('A' + i % 23);
	const char *comp[] = { "application/x-gzip", "application/x-bzip2", "none" };
	for (int c = 0; c < 3; c++) {
		xar_t x = xar_open("cl.xar", 1);
		printf("open %d %d\n", x != NULL, xar_opt_set(x, "compression", comp[c]));
		printf("add %d\n", xar_add_frombuffer(x, NULL, "f.bin", data, sizeof data) != NULL);
		printf("close %d\n", xar_close(x));
		x = xar_open("cl.xar", 0);
		xar_iter_t it = xar_iter_new();
		for (xar_file_t f = xar_file_first(x, it); f; f = xar_file_next(it)) {
			const char *name = "", *size = "", *enc = "", *sum = "";
			xar_prop_get(f, "name", &name); xar_prop_get(f, "data/size", &size);
			xar_prop_get(f, "data/encoding/style", &enc); xar_prop_get(f, "data/extracted-checksum", &sum);
			char *out = NULL; size_t n = 0;
			int r = xar_extract_tobuffersz(x, f, &out, &n);
			printf("%s %s %s %s extract %d %d\n", name, size, enc, sum, r, n == sizeof data && !memcmp(out, data, n));
			free(out);
		}
		xar_close(x);
		unlink("cl.xar");
	}
	return 0;
}
