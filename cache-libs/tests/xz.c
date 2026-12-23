/* The SDK has no lzma headers: the few declarations of the stable liblzma API used here. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
extern const char *lzma_version_string(void);
extern uint32_t lzma_version_number(void);
extern int lzma_easy_buffer_encode(uint32_t preset, int check, const void *a, const uint8_t *in, size_t in_size, uint8_t *out, size_t *out_pos, size_t out_size);
extern int lzma_stream_buffer_decode(uint64_t *memlimit, uint32_t flags, const void *a, const uint8_t *in, size_t *in_pos, size_t in_size, uint8_t *out, size_t *out_pos, size_t out_size);
extern uint32_t lzma_crc32(const uint8_t *buf, size_t size, uint32_t crc);
extern uint64_t lzma_crc64(const uint8_t *buf, size_t size, uint64_t crc);
extern uint64_t lzma_easy_encoder_memusage(uint32_t preset);
extern uint64_t lzma_easy_decoder_memusage(uint32_t preset);
extern size_t lzma_stream_buffer_bound(size_t n);
int main(void) {
	static uint8_t in[100000], c[120000], d[100000];
	for (size_t i = 0; i < sizeof in; i++) in[i] = (uint8_t)((i * 11 + i / 91) % 131);
	printf("version %s %u\n", lzma_version_string(), lzma_version_number());
	printf("crc32 %x crc64 %llx bound %zu\n", lzma_crc32(in, sizeof in, 0), lzma_crc64(in, sizeof in, 0), lzma_stream_buffer_bound(sizeof in));
	for (uint32_t preset = 0; preset <= 9; preset += 3) {
		size_t cp = 0, ip = 0, dp = 0; uint64_t lim = UINT64_MAX;
		int r = lzma_easy_buffer_encode(preset, 4, NULL, in, sizeof in, c, &cp, sizeof c);
		int u = lzma_stream_buffer_decode(&lim, 0, NULL, c, &ip, cp, d, &dp, sizeof d);
		printf("preset %u %d %d size %zu crc %x same %d mem %llu %llu\n", preset, r, u, cp, lzma_crc32(c, cp, 0),
		       !memcmp(in, d, sizeof in), lzma_easy_encoder_memusage(preset), lzma_easy_decoder_memusage(preset));
	}
	size_t ip = 0, dp = 0; uint64_t lim = UINT64_MAX;
	printf("bad %d\n", lzma_stream_buffer_decode(&lim, 0, NULL, in, &ip, 100, d, &dp, sizeof d));
	return 0;
}
