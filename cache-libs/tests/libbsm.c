#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <bsm/libbsm.h>
/* the SDK leaves token_t opaque: the layout of OpenBSM's struct au_token */
struct au_token_layout { unsigned char *t_data; size_t len; };
int main(void) {
	for (int i = 0; i < 20; i++) { u_short bsm = 0; u_int local = 0; au_errno_to_bsm(i); bsm = au_errno_to_bsm(i); au_bsm_to_errno(bsm, (int *)&local); printf("%d:%u:%u %s|", i, bsm, local, au_strerror(bsm)); }
	printf("\n");
	token_t *t[] = { au_to_text("hello"), au_to_path("/tmp/x"), au_to_arg32(1, "arg", 0x1234), au_to_return32(0, 42), au_to_opaque("abc", 3), au_to_exit(1, 2), au_to_seq(7), au_to_zonename("z") };
	for (int i = 0; i < 8; i++) {
		if (!t[i]) { printf("NULL\n"); continue; }
		struct au_token_layout *a = (struct au_token_layout *)t[i];
		for (size_t k = 0; k < a->len; k++) printf("%02x", a->t_data[k]);
		tokenstr_t s;
		if (au_fetch_tok(&s, a->t_data, (int)a->len) == 0) { printf(" id %d len %u", s.id, s.len); }
		printf("\n");
	}
	struct au_class_ent *c; int n = 0; setauclass();
	while ((c = getauclassent()) != NULL && n < 40) { printf("class %s %x %s\n", c->ac_name, c->ac_class, c->ac_desc); n++; }
	endauclass();
	struct au_event_ent *e = getauevnum(43190); printf("event %s\n", e ? e->ae_name : "none");
	au_mask_t m; char fl[] = "lo,+fr,-fw"; int r = getauditflagsbin(fl, &m); printf("flags %d %x %x\n", r, m.am_success, m.am_failure);
	return 0;
}
