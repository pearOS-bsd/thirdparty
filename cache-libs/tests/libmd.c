/* digests of libmd: strings, a file, a chunk of it, a descriptor */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#define DECL(P) extern char *P##Data(const void *, unsigned int, char *), *P##File(const char *, char *), \
	*P##FileChunk(const char *, char *, off_t, off_t), *P##Fd(int, char *), *P##FdChunk(int, char *, off_t, off_t);
DECL(MD4) DECL(MD5) DECL(SHA_) DECL(SHA1_) DECL(SHA224_) DECL(SHA256_) DECL(SHA384_) DECL(SHA512_)
static void out(const char *what, char *h) { printf("%s %s\n", what, h ? h : "(null)"); free(h); }
int main(void) {
	static char in[70000];
	for (size_t i = 0; i < sizeof in; i++) in[i] = (char)(i * 7 + i / 251);
	FILE *f = fopen("cl-md.bin", "w"); fwrite(in, 1, sizeof in, f); fclose(f);
#define RUN(P) do { out(#P " abc", P##Data("abc", 3, NULL)); out(#P " empty", P##Data("", 0, NULL)); \
	out(#P " big", P##Data(in, sizeof in, NULL)); out(#P " file", P##File("cl-md.bin", NULL)); \
	out(#P " chunk", P##FileChunk("cl-md.bin", NULL, 100, 5000)); int fd = open("cl-md.bin", O_RDONLY); \
	out(#P " fd", P##Fd(fd, NULL)); out(#P " fdchunk", P##FdChunk(fd, NULL, 7, 9)); close(fd); \
	out(#P " missing", P##File("cl-none", NULL)); } while (0)
	RUN(MD4); RUN(MD5); RUN(SHA_); RUN(SHA1_); RUN(SHA224_); RUN(SHA256_); RUN(SHA384_); RUN(SHA512_);
	unlink("cl-md.bin");
	return 0;
}
