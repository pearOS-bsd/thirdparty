#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <curl/curl.h>
static size_t out(char *p, size_t s, size_t n, void *u) { (void)u; fwrite(p, s, n, stdout); return s * n; }
/* a one-request HTTP server on 127.0.0.1, so nothing leaves the machine */
static int serve(void) {
	int s = socket(AF_INET, SOCK_STREAM, 0); struct sockaddr_in a = { 0 }; socklen_t l = sizeof a;
	a.sin_family = AF_INET; a.sin_addr.s_addr = inet_addr("127.0.0.1");
	bind(s, (struct sockaddr *)&a, sizeof a); listen(s, 4); getsockname(s, (struct sockaddr *)&a, &l);
	if (fork() == 0) {
		for (int k = 0; k < 2; k++) {
			int c = accept(s, NULL, NULL); char q[2048]; long n = read(c, q, sizeof q - 1); q[n > 0 ? n : 0] = 0;
			char *h = strstr(q, "Host:"); if (h) *h = 0;
			char r[4096]; int len = snprintf(r, sizeof r, "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n%s", strlen(q), q);
			write(c, r, (size_t)len); close(c);
		}
		_exit(0);
	}
	close(s);
	return ntohs(a.sin_port);
}
int main(void) {
	setvbuf(stdout, NULL, _IONBF, 0);
	curl_version_info_data *v = curl_version_info(CURLVERSION_NOW);
	printf("%s\nfeatures %x\nssl %s libz %s nghttp2 %s\n", curl_version(), v->features, v->ssl_version, v->libz_version, v->nghttp2_version);
	for (int i = 0; v->protocols[i]; i++) printf("%s ", v->protocols[i]);
	printf("\n");
	curl_global_init(CURL_GLOBAL_ALL);
	CURL *c = curl_easy_init();
	char *e = curl_easy_escape(c, "a b&c/d?\xc3\xa9", 0); printf("%s\n", e); curl_free(e);
	CURLU *u = curl_url(); char *part = NULL;
	printf("url %d\n", curl_url_set(u, CURLUPART_URL, "https://joe:pw@pearos.xyz:8443/a/../b?x=1#f", 0));
	CURLUPart parts[] = { CURLUPART_SCHEME, CURLUPART_USER, CURLUPART_HOST, CURLUPART_PORT, CURLUPART_PATH, CURLUPART_QUERY, CURLUPART_FRAGMENT, CURLUPART_URL };
	for (int i = 0; i < 8; i++) if (curl_url_get(u, parts[i], &part, 0) == 0) { printf("%s\n", part); curl_free(part); }
	curl_url_cleanup(u);
	FILE *f = fopen("cl-curl.txt", "w"); fputs("from a file\n", f); fclose(f);
	char path[1200], cwd[1000]; getcwd(cwd, sizeof cwd); snprintf(path, sizeof path, "file://%s/cl-curl.txt", cwd);
	curl_easy_setopt(c, CURLOPT_URL, path); curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, out);
	printf("file %d\n", curl_easy_perform(c));
	int port = serve();
	snprintf(path, sizeof path, "http://127.0.0.1:%d/hello?q=1", port);
	curl_easy_reset(c); curl_easy_setopt(c, CURLOPT_URL, path); curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, out);
	CURLcode r = curl_easy_perform(c); long code = 0; curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
	printf("\nget %d %ld\n", r, code);
	curl_easy_setopt(c, CURLOPT_POSTFIELDS, "a=1&b=2");
	r = curl_easy_perform(c); printf("\npost %d\n", r);
	for (int i = 0; i < 20; i++) printf("%s|", curl_easy_strerror((CURLcode)i));
	printf("\n");
	curl_easy_cleanup(c); curl_global_cleanup(); unlink("cl-curl.txt");
	return 0;
}
