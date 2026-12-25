/* libipsec: policy strings to sadb_x_policy messages and back */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
extern caddr_t ipsec_set_policy(const char *, int);
extern int ipsec_get_policylen(caddr_t);
extern char *ipsec_dump_policy(caddr_t, const char *);
extern const char *ipsec_strerror(void);
int main(void) {
	static const char *p[] = { "in bypass", "out discard", "out none", "in ipsec esp/transport//require",
		"out ipsec esp/tunnel/192.0.2.1-192.0.2.2/unique ah/transport//use", "out entrust",
		"sideways ipsec", "in ipsec xyz/transport//require", "" };
	for (size_t i = 0; i < sizeof p / sizeof *p; i++) {
		caddr_t b = ipsec_set_policy(p[i], (int)strlen(p[i]));
		if (!b) { printf("\"%s\": error %s\n", p[i], ipsec_strerror()); continue; }
		int n = ipsec_get_policylen(b);
		printf("\"%s\": len %d", p[i], n);
		for (int k = 0; k < n; k++) printf(" %02x", (unsigned char)b[k]);
		char *d = ipsec_dump_policy(b, NULL);
		printf("\n  %s\n", d ? d : ipsec_strerror());
		free(d); free(b);
	}
	return 0;
}
