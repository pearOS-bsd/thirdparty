/* offline: names, queries and base64 of libresolv */
#include <arpa/inet.h>
#include <arpa/nameser.h>
#include <netinet/in.h>
#include <resolv.h>
#include <stdio.h>
#include <string.h>
int main(void) {
	struct __res_state s; memset(&s, 0, sizeof s);
	printf("init %d\n", res_ninit(&s));
	unsigned char q[512];
	int n = res_nmkquery(&s, ns_o_query, "www.example.org", ns_c_in, ns_t_aaaa, NULL, 0, NULL, q, sizeof q);
	printf("query %d:", n); for (int i = 2; i < n; i++) printf("%02x", q[i]); printf("\n");
	ns_msg m; printf("parse %d count %d\n", ns_initparse(q, n, &m), ns_msg_count(m, ns_s_qd));
	ns_rr rr; printf("rr %d %s %d\n", ns_parserr(&m, ns_s_qd, 0, &rr), ns_rr_name(rr), ns_rr_type(rr));
	char b[128]; printf("b64 %d %s\n", b64_ntop((const unsigned char *)"pearOS BSD", 10, b, sizeof b), b);
	unsigned char bin[64]; printf("back %d\n", b64_pton(b, bin, sizeof bin));
	res_ndestroy(&s);
	return 0;
}
