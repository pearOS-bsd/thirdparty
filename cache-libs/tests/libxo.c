/* libxo: the four output styles of the same calls */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* <libxo/xo.h> is not in the SDK */
typedef struct xo_handle_s xo_handle_t;
extern xo_handle_t *xo_create_to_file(FILE *, unsigned, unsigned long long);
extern int xo_emit_h(xo_handle_t *, const char *, ...);
extern int xo_open_container_h(xo_handle_t *, const char *), xo_close_container_h(xo_handle_t *, const char *);
extern int xo_open_list_h(xo_handle_t *, const char *), xo_close_list_h(xo_handle_t *, const char *);
extern int xo_open_instance_h(xo_handle_t *, const char *), xo_close_instance_h(xo_handle_t *, const char *);
extern int xo_finish_h(xo_handle_t *), xo_parse_args(int, char **), xo_emit(const char *, ...), xo_finish(void);
extern void xo_destroy(xo_handle_t *), xo_error_h(xo_handle_t *, const char *, ...);
extern const char xo_version[], xo_version_extra[];
int main(void) {
	printf("version [%s] [%s]\n", xo_version, xo_version_extra);
	fflush(stdout);
	for (unsigned style = 0; style < 4; style++) {	/* text, XML, JSON, HTML */
		xo_handle_t *x = xo_create_to_file(stdout, style, 0x10);
		xo_open_container_h(x, "top");
		xo_open_list_h(x, "item");
		for (int i = 0; i < 3; i++) {
			xo_open_instance_h(x, "item");
			xo_emit_h(x, "{k:name/%s} {:size/%8d}{U:kB} {h,hn-decimal:big/%llu}\n", "a<b>\"c", i * 12345, 123456789ULL * i);
			xo_close_instance_h(x, "item");
		}
		xo_close_list_h(x, "item");
		xo_emit_h(x, "{Lwc:Total}{:total/%d}\n", 3);
		xo_error_h(x, "bad %s", "thing");
		xo_close_container_h(x, "top");
		xo_finish_h(x);
		xo_destroy(x);
		printf("\n");
		fflush(stdout);
	}
	char *av[] = { "t", "--libxo", "json,pretty", "rest", NULL };
	int ac = xo_parse_args(4, av);
	printf("args %d %s\n", ac, av[1]);
	fflush(stdout);
	xo_emit("{:a/%d}{:b/%s}\n", 1, "two");
	xo_finish();
	return 0;
}
