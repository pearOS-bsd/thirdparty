/* libcoretls_cfhelpers: version conversions and buffers (no SDK headers: declared here). */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <dlfcn.h>
typedef struct { size_t length; uint8_t *data; } buf_t;
int main(void) {
	void *h = dlopen("/usr/lib/libcoretls_cfhelpers.dylib", RTLD_NOW);
	if (!h) { printf("%s\n", dlerror()); return 1; }
	int (*from)(int) = (int (*)(int))dlsym(h, "tls_helper_SSLProtocol_from_version");
	int (*to)(int) = (int (*)(int))dlsym(h, "tls_helper_version_from_SSLProtocol");
	int v[] = { 0, 0x300, 0x301, 0x302, 0x303, 0x304, 0xfeff, 0xfefd, 77 };
	for (unsigned i = 0; i < sizeof v / sizeof *v; i++) printf("from %d %d\n", v[i], from(v[i]));
	for (int i = -1; i < 12; i++) printf("to %d %d\n", i, to(i));
	int (*alloc)(buf_t *, size_t) = (int (*)(buf_t *, size_t))dlsym(h, "SSLAllocBuffer");
	int (*re)(buf_t *, size_t) = (int (*)(buf_t *, size_t))dlsym(h, "SSLReallocBuffer");
	int (*fr)(buf_t *) = (int (*)(buf_t *))dlsym(h, "SSLFreeBuffer");
	buf_t b = { 0, 0 };
	int r = alloc(&b, 8); printf("alloc %d %zu\n", r, b.length);
	memcpy(b.data, "pearOS!", 8);
	r = re(&b, 64); printf("realloc %d %zu %s\n", r, b.length, b.data);
	r = fr(&b); printf("free %d %zu %d\n", r, b.length, b.data != NULL);
	return 0;
}
