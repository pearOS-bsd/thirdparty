/* The SDK has no pcre2 headers: the declarations of the stable PCRE2 8-bit API used here. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef struct pcre2_real_code pcre2_code;
typedef struct pcre2_real_match_data pcre2_match_data;
extern pcre2_code *pcre2_compile_8(const uint8_t *, size_t, uint32_t, int *, size_t *, void *);
extern pcre2_match_data *pcre2_match_data_create_from_pattern_8(const pcre2_code *, void *);
extern int pcre2_match_8(const pcre2_code *, const uint8_t *, size_t, size_t, uint32_t, pcre2_match_data *, void *);
extern size_t *pcre2_get_ovector_pointer_8(pcre2_match_data *);
extern int pcre2_get_error_message_8(int, uint8_t *, size_t);
extern int pcre2_config_8(uint32_t, void *);
extern int pcre2_substitute_8(const pcre2_code *, const uint8_t *, size_t, size_t, uint32_t, pcre2_match_data *, void *, const uint8_t *, size_t, uint8_t *, size_t *);
int main(void) {
	const char *pats[] = { "(\\d{4})-(\\d\\d)", "\\p{Lu}+", "(?i)hello|w(or)ld", "a(b", "(?<n>x+)\\k<n>" };
	const char *subj = "Date 2026-12 HELLO world ABC xxxx \xc3\x89";
	char ver[64] = ""; pcre2_config_8(11, ver); printf("version %s\n", ver);
	for (int i = 0; i < 5; i++) {
		int err = 0; size_t off = 0;
		pcre2_code *re = pcre2_compile_8((const uint8_t *)pats[i], ~(size_t)0, 0x80000, &err, &off, NULL);
		if (!re) { uint8_t m[128]; pcre2_get_error_message_8(err, m, sizeof m); printf("%d error %s %zu\n", i, m, off); continue; }
		pcre2_match_data *md = pcre2_match_data_create_from_pattern_8(re, NULL);
		int n = pcre2_match_8(re, (const uint8_t *)subj, strlen(subj), 0, 0, md, NULL);
		size_t *ov = pcre2_get_ovector_pointer_8(md);
		printf("%d rc %d", i, n);
		for (int k = 0; k < n; k++) printf(" %zu-%zu", ov[2 * k], ov[2 * k + 1]);
		uint8_t out[256]; size_t outn = sizeof out;
		int s = pcre2_substitute_8(re, (const uint8_t *)subj, strlen(subj), 0, 0x100, NULL, NULL, (const uint8_t *)"<$0>", 4, out, &outn);
		printf(" sub %d %s\n", s, s >= 0 ? (char *)out : "");
	}
	return 0;
}
