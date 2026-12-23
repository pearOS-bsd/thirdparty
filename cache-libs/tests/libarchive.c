#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
struct archive; struct archive_entry;
extern const char *archive_version_string(void);
extern struct archive *archive_write_new(void), *archive_read_new(void);
extern struct archive_entry *archive_entry_new(void);
extern int archive_write_set_format_by_name(struct archive *, const char *);
extern int archive_write_add_filter_by_name(struct archive *, const char *);
extern int archive_write_open_memory(struct archive *, void *, size_t, size_t *);
extern int archive_write_header(struct archive *, struct archive_entry *);
extern long archive_write_data(struct archive *, const void *, size_t);
extern int archive_write_close(struct archive *), archive_write_free(struct archive *), archive_read_free(struct archive *);
extern void archive_entry_set_pathname(struct archive_entry *, const char *);
extern void archive_entry_set_size(struct archive_entry *, int64_t);
extern void archive_entry_set_filetype(struct archive_entry *, unsigned int);
extern void archive_entry_set_perm(struct archive_entry *, mode_t);
extern void archive_entry_set_mtime(struct archive_entry *, long, long);
extern void archive_entry_free(struct archive_entry *);
extern const char *archive_entry_pathname(struct archive_entry *);
extern int64_t archive_entry_size(struct archive_entry *);
extern int archive_read_support_filter_all(struct archive *), archive_read_support_format_all(struct archive *);
extern int archive_read_open_memory(struct archive *, const void *, size_t);
extern int archive_read_next_header(struct archive *, struct archive_entry **);
extern long archive_read_data(struct archive *, void *, size_t);
extern const char *archive_format_name(struct archive *), *archive_filter_name(struct archive *, int), *archive_error_string(struct archive *);
int main(void) {
	static char buf[400000], data[10000], back[20000];
	for (size_t i = 0; i < sizeof data; i++) data[i] = (char)('a' + (i * 3 + i / 50) % 26);
	setvbuf(stdout, NULL, _IONBF, 0);
	printf("version %s\n", archive_version_string());
	const char *formats[] = { "ustar", "pax", "cpio", "newc", "zip", "7zip", "xar", "iso9660", "gnutar", "shar", "ar", "mtree" };
	const char *filters[] = { "none", "gzip", "bzip2", "xz", "lzma", "compress", "uuencode", "b64encode" };
	for (unsigned f = 0; f < sizeof formats / sizeof *formats; f++)
		for (unsigned g = 0; g < sizeof filters / sizeof *filters; g += (f == 1 ? 1 : 8)) {
			size_t used = 0;
			struct archive *w = archive_write_new();
			int a = archive_write_set_format_by_name(w, formats[f]), b = g == 0 ? 0 : archive_write_add_filter_by_name(w, filters[g]);
			int o = archive_write_open_memory(w, buf, sizeof buf, &used);
			struct archive_entry *e = archive_entry_new();
			archive_entry_set_pathname(e, "dir/file.txt"); archive_entry_set_size(e, sizeof data);
			archive_entry_set_filetype(e, S_IFREG); archive_entry_set_perm(e, 0644); archive_entry_set_mtime(e, 1700000000, 0);
			int h = archive_write_header(w, e); long n = archive_write_data(w, data, sizeof data);
			int cl = archive_write_close(w);
			archive_entry_free(e); archive_write_free(w);
			printf("%s/%s %d %d %d %d %ld %d", formats[f], filters[g], a, b, o, h, n, cl);
			struct archive *r = archive_read_new();
			archive_read_support_filter_all(r); archive_read_support_format_all(r);
			if (archive_read_open_memory(r, buf, used) == 0) {
				struct archive_entry *re;
				while (archive_read_next_header(r, &re) == 0) {
					long got = archive_read_data(r, back, sizeof back);
					printf(" [%s %lld %ld %d %s/%s]", archive_entry_pathname(re), (long long)archive_entry_size(re), got,
					       got == (long)sizeof data && !memcmp(back, data, sizeof data), archive_format_name(r), archive_filter_name(r, 0));
				}
			}
			printf("\n");
			archive_read_free(r);
		}
	return 0;
}
