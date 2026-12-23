#include <stdio.h>
#include <stdint.h>
#include <sys/types.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <util.h>
/* <libutil.h> is not in the SDK */
extern int humanize_number(char *, size_t, int64_t, const char *, int, int);
extern int expand_number(const char *, uint64_t *);
struct pidfh;
extern struct pidfh *pidfile_open(const char *, mode_t, pid_t *);
extern int pidfile_write(struct pidfh *), pidfile_remove(struct pidfh *);
#define HN_DECIMAL 0x01
#define HN_B 0x04
#define HN_DIVISOR_1000 0x08
#define HN_AUTOSCALE 0x20
int main(void) {
	long long v[] = { 0, 1, 999, 1000, 1023, 1024, 1536, 999999, 1048576, 123456789012LL, -5000 };
	for (int i = 0; i < 11; i++) {
		char a[8], b[8];
		int x = humanize_number(a, sizeof a, v[i], "B", HN_AUTOSCALE, HN_B | HN_DECIMAL);
		int y = humanize_number(b, sizeof b, v[i], "", HN_AUTOSCALE, HN_DIVISOR_1000);
		printf("%lld %d %s %d %s\n", v[i], x, a, y, b);
	}
	const char *e[] = { "10", "2k", "3M", "1g", "4t", "x", "5q", "" };
	for (int i = 0; i < 8; i++) { uint64_t n = 0; errno = 0; int r = expand_number(e[i], &n); printf("%s %d %llu %d\n", e[i], r, (unsigned long long)n, r ? errno : 0); }
	pid_t other = 0;
	struct pidfh *p = pidfile_open("cl.pid", 0600, &other);
	printf("open %d write %d\n", p != NULL, pidfile_write(p));
	printf("second %d errno %d other %d\n", pidfile_open("cl.pid", 0600, &other) == NULL, errno, other == getpid());
	printf("remove %d\n", pidfile_remove(p));
	return 0;
}
