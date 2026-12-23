/* The SDK has no pcre headers: the declarations of the stable PCRE1 API used here. */
#include <stdio.h>
#include <string.h>
typedef struct real_pcre pcre;
extern pcre *pcre_compile(const char *, int, const char **, int *, const unsigned char *);
extern int pcre_exec(const pcre *, const void *, const char *, int, int, int, int *, int);
extern const char *pcre_version(void);
extern int pcre_config(int, void *);
typedef struct { void *p; size_t n; size_t off; int cflags; } posix_re;
typedef struct { int so, eo; } posix_match;
extern int regcomp(posix_re *, const char *, int);
extern int regexec(const posix_re *, const char *, size_t, posix_match *, int);
int main(void) {
	const char *pats[] = { "(\\d{4})-(\\d\\d)", "\\p{Lu}+", "(?i)hello|w(or)ld", "a(b", "(?<n>x+)\\k<n>" };
	const char *subj = "Date 2026-12 HELLO world ABC xxxx \xc3\x89";
	printf("version %s\n", pcre_version());
	int v = -1; pcre_config(0, &v); printf("utf8 %d\n", v);
	v = -1; pcre_config(6, &v); printf("ucp %d\n", v);
	for (int i = 0; i < 5; i++) {
		const char *e = ""; int off = 0, ov[30];
		pcre *re = pcre_compile(pats[i], 0x800, &e, &off, NULL);
		if (!re) { printf("%d error %s %d\n", i, e, off); continue; }
		int n = pcre_exec(re, NULL, subj, (int)strlen(subj), 0, 0, ov, 30);
		printf("%d rc %d", i, n);
		for (int k = 0; k < n; k++) printf(" %d-%d", ov[2 * k], ov[2 * k + 1]);
		printf("\n");
	}
	posix_re r; posix_match m[2];
	int c = regcomp(&r, "w(or)ld", 0);
	int x = c ? -1 : regexec(&r, subj, 2, m, 0);
	printf("posix %d %d %d %d\n", c, x, x ? 0 : m[0].so, x ? 0 : m[1].eo);
	return 0;
}
