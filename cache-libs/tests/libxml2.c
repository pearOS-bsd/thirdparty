#include <stdio.h>
#include <string.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libxml/xpath.h>
#include <libxml/xpathInternals.h>
#include <libxml/HTMLparser.h>
#include <libxml/xmlwriter.h>
#include <libxml/xmlschemas.h>
#include <libxml/encoding.h>
static void quiet(void *c, const char *m, ...) { (void)c; (void)m; }
static void dump(xmlDocPtr d) { xmlChar *o = NULL; int n = 0; xmlDocDumpFormatMemoryEnc(d, &o, &n, "UTF-8", 1); printf("%d %s\n", n, o ? (char *)o : ""); xmlFree(o); }
int main(void) {
	xmlSetGenericErrorFunc(NULL, quiet);
	const char *x = "<?xml version='1.0'?><r xmlns:p='urn:p'><i n='1'>one</i><i n='2'>t\xc3\xa9o</i><p:q/></r>";
	xmlDocPtr d = xmlReadMemory(x, (int)strlen(x), "a.xml", NULL, XML_PARSE_NOBLANKS);
	dump(d);
	xmlXPathContextPtr c = xmlXPathNewContext(d);
	xmlXPathRegisterNs(c, BAD_CAST "p", BAD_CAST "urn:p");
	const char *e[] = { "count(//i)", "string(//i[@n='2'])", "sum(//@n)", "name(//p:q)", "translate('abc','ab','AB')", "//i[position()=last()]/@n" };
	for (int i = 0; i < 6; i++) {
		xmlXPathObjectPtr o = xmlXPathEvalExpression(BAD_CAST e[i], c);
		xmlChar *s = xmlXPathCastToString(o);
		printf("%s -> %s (%d)\n", e[i], s, o->type);
		xmlFree(s); xmlXPathFreeObject(o);
	}
	const char *h = "<html><body><p>one<p>two &nbsp; &copy;<ul><li>x</body>";
	htmlDocPtr hd = htmlReadMemory(h, (int)strlen(h), "a.html", NULL, HTML_PARSE_NOERROR | HTML_PARSE_NOWARNING);
	dump(hd);
	xmlBufferPtr b = xmlBufferCreate();
	xmlTextWriterPtr w = xmlNewTextWriterMemory(b, 0);
	xmlTextWriterStartDocument(w, NULL, "UTF-8", NULL);
	xmlTextWriterStartElement(w, BAD_CAST "w");
	xmlTextWriterWriteAttribute(w, BAD_CAST "k", BAD_CAST "<&\">");
	xmlTextWriterWriteBase64(w, "hello", 0, 5);
	xmlTextWriterEndDocument(w);
	xmlFreeTextWriter(w);
	printf("%s\n", xmlBufferContent(b));
	const char *xsd = "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema'><xs:element name='n' type='xs:int'/></xs:schema>";
	xmlSchemaParserCtxtPtr pc = xmlSchemaNewMemParserCtxt(xsd, (int)strlen(xsd));
	xmlSchemaPtr sc = xmlSchemaParse(pc);
	xmlSchemaValidCtxtPtr vc = xmlSchemaNewValidCtxt(sc);
	xmlSchemaSetValidErrors(vc, quiet, quiet, NULL);
	const char *v[] = { "<n>5</n>", "<n>x</n>" };
	for (int i = 0; i < 2; i++) {
		xmlDocPtr q = xmlReadMemory(v[i], (int)strlen(v[i]), NULL, NULL, 0);
		printf("valid %d\n", xmlSchemaValidateDoc(vc, q) == 0);
		xmlFreeDoc(q);
	}
	printf("bad %d\n", xmlReadMemory("<a><b></a>", 10, NULL, NULL, XML_PARSE_NOERROR) != NULL);
	const char *enc[] = { "UTF-16", "ISO-8859-2", "windows-1251", "SHIFT_JIS", "nope" };
	for (int i = 0; i < 5; i++) printf("encoder %s %d\n", enc[i], xmlFindCharEncodingHandler(enc[i]) != NULL);
	int features[] = { XML_WITH_THREAD, XML_WITH_HTTP, XML_WITH_FTP, XML_WITH_ICU, XML_WITH_ICONV, XML_WITH_ZLIB, XML_WITH_LZMA, XML_WITH_C14N, XML_WITH_SCHEMATRON, XML_WITH_MODULES, XML_WITH_DEBUG, XML_WITH_LEGACY, XML_WITH_SAX1, XML_WITH_PUSH, XML_WITH_VALID, XML_WITH_XINCLUDE, XML_WITH_CATALOG, XML_WITH_REGEXP, XML_WITH_PATTERN };
	for (unsigned i = 0; i < sizeof features / sizeof *features; i++) printf("feature %u %d\n", i, xmlHasFeature(features[i]));
	return 0;
}
