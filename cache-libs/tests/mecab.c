/* The SDK has no MeCab headers: version and the answer without a dictionary. */
#include <stdio.h>
#include <dlfcn.h>
int main(void) {
	void *h = dlopen("/usr/lib/libmecab.dylib", RTLD_NOW);
	if (!h) { printf("%s\n", dlerror()); return 1; }
	const char *(*version)(void) = (const char *(*)(void))dlsym(h, "mecab_version");
	void *(*make)(const char *) = (void *(*)(const char *))dlsym(h, "mecab_new2");
	const char *(*err)(void *) = (const char *(*)(void *))dlsym(h, "mecab_strerror");
	printf("version %s\n", version());
	void *m = make("-r /nonexistent/mecabrc -d /nonexistent");
	printf("new %d %d\n", m != NULL, m == NULL && err(NULL) != NULL);
	return 0;
}
