/* libsbuf: usbuf(9) */
#include <stdio.h>
#include <string.h>
#include <usbuf.h>
static int drain(void *arg, const char *p, int n) { int k = n > 5 ? 5 : n; printf("[%.*s]", k, p); (void)arg; return k; }
int main(void) {
	struct sbuf *s = sbuf_new_auto();
	for (int i = 0; i < 300; i++) sbuf_printf(s, "%d,", i);
	sbuf_cat(s, "end \n"); sbuf_putc(s, 'x'); sbuf_bcat(s, "yz!!", 2); sbuf_trim(s);
	printf("finish %d len %zd error %d done %d\n%s\n", sbuf_finish(s), sbuf_len(s), sbuf_error(s), sbuf_done(s), sbuf_data(s));
	sbuf_clear(s); sbuf_cpy(s, "abc"); sbuf_nl_terminate(s); sbuf_finish(s);
	printf("%s len %zd\n", sbuf_data(s), sbuf_len(s));
	sbuf_delete(s);
	char fixed[16];
	s = sbuf_new(NULL, fixed, sizeof fixed, SBUF_FIXEDLEN);
	sbuf_printf(s, "%s", "0123456789abcdefgh");
	int r = sbuf_finish(s);
	printf("fixed %d error %d %s\n", r, sbuf_error(s), sbuf_data(s));
	sbuf_delete(s);
	s = sbuf_new_auto(); sbuf_set_drain(s, drain, NULL);
	sbuf_cat(s, "drained through a callback"); printf(" finish %d\n", sbuf_finish(s)); sbuf_delete(s);
	s = sbuf_new_auto(); sbuf_hexdump(s, "hexdump of this text, two lines", 32, NULL, 0); sbuf_finish(s);
	printf("%s\n", sbuf_data(s)); sbuf_delete(s);
	return 0;
}
