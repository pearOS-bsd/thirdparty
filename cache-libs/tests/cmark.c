/* The SDK has no cmark-gfm headers: the declarations used here. */
#include <stdio.h>
#include <string.h>
extern const char *cmark_version_string(void);
extern void cmark_gfm_core_extensions_ensure_registered(void);
extern void *cmark_find_syntax_extension(const char *);
extern void *cmark_parser_new(int);
extern int cmark_parser_attach_syntax_extension(void *, void *);
extern void cmark_parser_feed(void *, const char *, size_t);
extern void *cmark_parser_finish(void *);
extern void *cmark_parser_get_syntax_extensions(void *);
extern char *cmark_render_html(void *, int, void *);
extern char *cmark_render_xml(void *, int);
extern char *cmark_render_commonmark(void *, int, int);
extern char *cmark_render_latex(void *, int, int);
extern char *cmark_render_man(void *, int, int);
int main(void) {
	const char *md = "# Title\n\nSome *emph* and **strong** `code` www.pearos.xyz ~~gone~~ [l](http://x \"t\")\n\n| a | b |\n|:--|--:|\n| 1 | 2 |\n\n- [x] done\n- [ ] not\n\n> q\n\n```c\nint x;\n```\n<script>x</script>\nfoot[^1]\n\n[^1]: note\n";
	const char *ext[] = { "table", "strikethrough", "autolink", "tagfilter", "tasklist" };
	printf("version %s\n", cmark_version_string());
	cmark_gfm_core_extensions_ensure_registered();
	void *p = cmark_parser_new(1 << 13);
	for (int i = 0; i < 5; i++) { void *e = cmark_find_syntax_extension(ext[i]); printf("%s %d %d\n", ext[i], e != NULL, e ? cmark_parser_attach_syntax_extension(p, e) : 0); }
	cmark_parser_feed(p, md, strlen(md));
	void *doc = cmark_parser_finish(p);
	puts(cmark_render_html(doc, 0, cmark_parser_get_syntax_extensions(p)));
	puts(cmark_render_xml(doc, 0));
	puts(cmark_render_commonmark(doc, 0, 40));
	puts(cmark_render_latex(doc, 0, 40));
	puts(cmark_render_man(doc, 0, 40));
	return 0;
}
