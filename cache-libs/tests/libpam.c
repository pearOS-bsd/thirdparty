#include <stdio.h>
#include <stdlib.h>
#include <security/pam_appl.h>
static int conv(int n, const struct pam_message **m, struct pam_response **r, void *d) { (void)n; (void)m; (void)r; (void)d; return PAM_CONV_ERR; }
int main(void) {
	struct pam_conv c = { conv, NULL }; pam_handle_t *h = NULL;
	for (int i = 0; i < 32; i++) printf("%d %s\n", i, pam_strerror(NULL, i));
	int r = pam_start("cups", "nobody", &c, &h);
	printf("start %d\n", r);
	if (r) return 0;
	const void *v = NULL;
	printf("set %d\n", pam_set_item(h, PAM_TTY, "tty9"));
	printf("get %d %s\n", pam_get_item(h, PAM_TTY, &v), (const char *)v);
	pam_get_item(h, PAM_SERVICE, &v); printf("service %s\n", (const char *)v);
	printf("env %d %d\n", pam_putenv(h, "A=1"), pam_putenv(h, "B=2"));
	printf("getenv %s %s\n", pam_getenv(h, "A"), pam_getenv(h, "Z") ? "?" : "(null)");
	char **l = pam_getenvlist(h); for (int i = 0; l && l[i]; i++) printf("%s\n", l[i]);
	printf("data %d\n", pam_set_data(h, "k", "v", NULL));
	const char *u = NULL; printf("user %d", pam_get_user(h, &u, NULL)); printf(" %s\n", u);
	printf("acct %d\n", pam_acct_mgmt(h, 0));
	printf("end %d\n", pam_end(h, 0));
	return 0;
}
