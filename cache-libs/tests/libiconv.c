#include <errno.h>
#include <iconv.h>
#include <stdio.h>
#include <string.h>
int main(void) {
	static const char *to[] = { "UTF-16LE", "UTF-32BE", "ISO-8859-1", "ISO-8859-2", "MACROMAN", "SHIFT_JIS", "EUC-KR", "KOI8-R", "UTF-8-MAC" };
	const char *src = "caf\xc3\xa9 \xc8\x99i \xe6\x97\xa5 \xed\x95\x9c \xd0\x96";
	for (size_t i = 0; i < sizeof to / sizeof *to; i++) {
		iconv_t c = iconv_open(to[i], "UTF-8");
		if (c == (iconv_t)-1) { printf("%s open %d\n", to[i], errno); continue; }
		char out[256], *in = (char *)src, *o = out; size_t il = strlen(src), ol = sizeof out;
		errno = 0;
		size_t r = iconv(c, &in, &il, &o, &ol);
		printf("%s %zd %d left %zu:", to[i], r, r == (size_t)-1 ? errno : 0, il);
		for (char *p = out; p < o; p++) printf("%02x", (unsigned char)*p);
		printf("\n");
		iconv_close(c);
	}
	return 0;
}
