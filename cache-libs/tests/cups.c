#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cups/cups.h>
#include <dlfcn.h>
int main(void) {
	char b[256], scheme[32], user[64], host[64], res[128]; int port = 0;
	const char *u[] = { "ipp://joe@print.example:631/printers/a%20b?x=1", "https://[::1]/admin", "socket://h:9100", "bad uri" };
	for (int i = 0; i < 4; i++) {
		int r = httpSeparateURI(HTTP_URI_CODING_ALL, u[i], scheme, sizeof scheme, user, sizeof user, host, sizeof host, &port, res, sizeof res);
		if (r >= 0) printf("%d %s [%s] [%s] %d %s\n", r, scheme, user, host, port, res); else printf("%d\n", r);
	}
	printf("%s\n", httpEncode64_2(b, sizeof b, "hello, printer", 14));
	int n = sizeof b; httpDecode64_2(b, &n, "aGVsbG8="); printf("%.*s %d\n", n, b, n);
	for (int s = 100; s <= 505; s += 101) printf("%d %s\n", s, httpStatus(s));
	printf("%s\n", httpGetDateString2(1700000000, b, sizeof b));
	ipp_t *req = ippNewRequest(IPP_OP_GET_PRINTER_ATTRIBUTES);
	ippAddString(req, IPP_TAG_OPERATION, IPP_TAG_URI, "printer-uri", NULL, "ipp://x/p");
	ippAddInteger(req, IPP_TAG_OPERATION, IPP_TAG_INTEGER, "copies", 3);
	printf("len %zu op %s\n", ippLength(req), ippOpString(ippGetOperation(req)));
	for (ipp_attribute_t *a = ippFirstAttribute(req); a; a = ippNextAttribute(req)) {
		ippAttributeString(a, b, sizeof b);
		printf("%s %s\n", ippGetName(a) ? ippGetName(a) : "-", b);
	}
	ippDelete(req);
	cups_option_t *o = NULL; int no = cupsParseOptions("a=1 b='two words' landscape noc", 0, &o);
	for (int i = 0; i < no; i++) printf("%s=%s\n", o[i].name, o[i].value);
	cups_array_t *ar = cupsArrayNew3((cups_array_func_t)strcmp, NULL, NULL, 0, NULL, NULL);
	cupsArrayAdd(ar, (void *)"b"); cupsArrayAdd(ar, (void *)"a");
	printf("%d %s\n", cupsArrayCount(ar), (char *)cupsArrayFirst(ar));
	for (int e = 0; e < 8; e++) printf("%s|", ippErrorString((ipp_status_t)(0x400 + e)));
	printf("\n");
	int (*scheme_of)(const char *, char *, int) = (int (*)(const char *, char *, int))dlsym(RTLD_DEFAULT, "httpSchemeFromURI");
	const char *(*clean)(void *, const char *) = (const char *(*)(void *, const char *))dlsym(RTLD_DEFAULT, "_cupsSanitizedMessageLookup");
	const char *x[] = { "ipp://h/p", "//h/p", "/tmp/a", "HTTP-x+y.z:rest", "noscheme", ".x:y", "a b:c", "abcdefghijklmnop:x", "x" };
	for (int i = 0; i < 9; i++) { char sc[10] = ""; int r = scheme_of(x[i], sc, sizeof sc); printf("%d %s\n", r, sc); }
	printf("%s\n", clean(NULL, "a key"));
	return 0;
}
