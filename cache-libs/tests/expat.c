#include <stdio.h>
#include <string.h>
#include <expat.h>
static int depth;
static void start(void *u, const XML_Char *n, const XML_Char **a) {
	printf("%*s<%s", depth++ * 2, "", n);
	for (; *a; a += 2) printf(" %s=%s", a[0], a[1]);
	printf("> line %lu col %lu\n", XML_GetCurrentLineNumber(u), XML_GetCurrentColumnNumber(u));
}
static void end(void *u, const XML_Char *n) { (void)u; (void)n; depth--; }
static void text(void *u, const XML_Char *s, int l) { (void)u; printf("text %d [%.*s]\n", l, l, s); }
int main(void) {
	const char *docs[] = {
		"<?xml version='1.0'?><!DOCTYPE a [<!ENTITY e \"ent\">]>\n<a x='1'>\n <b y='&e;'>t &amp; &#x41; &e;</b>\n <!-- c --><![CDATA[<raw>]]></a>",
		"<a xmlns:p='urn:x'><p:c p:d='2'/></a>",
		"<a><b></a>", "", "<?xml version='1.0' encoding='ISO-8859-1'?><a>\xe9</a>",
	};
	printf("version %s\n", XML_ExpatVersion());
	for (const XML_Feature *f = XML_GetFeatureList(); f->feature; f++) printf("feature %s %ld\n", f->name, f->value);
	for (unsigned i = 0; i < sizeof docs / sizeof *docs; i++) {
		XML_Parser p = i == 1 ? XML_ParserCreateNS(NULL, '|') : XML_ParserCreate(NULL);
		XML_SetUserData(p, p);
		XML_SetElementHandler(p, start, end);
		XML_SetCharacterDataHandler(p, text);
		depth = 0;
		int r = XML_Parse(p, docs[i], (int)strlen(docs[i]), 1);
		printf("doc %u result %d error %s\n", i, r, r ? "none" : XML_ErrorString(XML_GetErrorCode(p)));
		XML_ParserFree(p);
	}
	return 0;
}
