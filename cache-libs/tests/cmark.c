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
extern void *cmark_parse_document(const char *, size_t, int);
extern void *cmark_node_first_child(void *), *cmark_node_next(void *), *cmark_node_nth_child(void *, int);
extern const char *cmark_node_get_type_string(void *), *cmark_node_get_attributes(void *);
extern int cmark_node_get_list_marker(void *), cmark_node_get_backtick_count(void *);
static void walk(void *n, int depth) {
	for (; n; n = cmark_node_next(n)) {
		const char *a = cmark_node_get_attributes(n), *t = cmark_node_get_type_string(n);
		printf("%*s%s attr=%s marker=%d ticks=%d\n", depth * 2, "", t, a ? a : "-", cmark_node_get_list_marker(n), strcmp(t, "code") ? 0 : cmark_node_get_backtick_count(n));
		walk(cmark_node_first_child(n), depth + 1);
	}
}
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
	const char *a = "^[styled](color: red) and ``a`b``\n\n+ plus\n\n* star\n\n1) one\n";
	void *d2 = cmark_parse_document(a, strlen(a), 0);
	walk(d2, 0);
	printf("nth %s\n", cmark_node_get_type_string(cmark_node_nth_child(d2, 1)));
	return 0;
}
