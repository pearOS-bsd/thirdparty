#include <stdio.h>
#include <string.h>
#include <libxml/parser.h>
#include <libxslt/transform.h>
#include <libxslt/xsltutils.h>
#include <libexslt/exslt.h>
int main(void) {
	exsltRegisterAll();
	const char *s = "<xsl:stylesheet version='1.0' xmlns:xsl='http://www.w3.org/1999/XSL/Transform' xmlns:m='http://exslt.org/math' xmlns:s='http://exslt.org/strings' xmlns:d='http://exslt.org/dates-and-times' exclude-result-prefixes='m s d'>"
		"<xsl:output indent='yes'/><xsl:param name='p'/><xsl:template match='/r'><out p='{$p}' max='{m:max(i)}' v='{system-property(\"xsl:vendor\")}' y='{d:year(\"2026-12-23\")}'>"
		"<xsl:for-each select='i'><xsl:sort select='.' data-type='number' order='descending'/><n><xsl:number value='position()' format='i'/>:<xsl:value-of select='format-number(.,\"#,##0.00\")'/></n></xsl:for-each>"
		"<xsl:for-each select='s:tokenize(\"a b\")'><t><xsl:value-of select='.'/></t></xsl:for-each></out></xsl:template></xsl:stylesheet>";
	const char *x = "<r><i>5</i><i>1200</i><i>7</i></r>";
	xsltStylesheetPtr st = xsltParseStylesheetDoc(xmlReadMemory(s, (int)strlen(s), "s.xsl", NULL, 0));
	xmlDocPtr d = xmlReadMemory(x, (int)strlen(x), "a.xml", NULL, 0);
	const char *params[] = { "p", "'hi'", NULL };
	xmlDocPtr r = xsltApplyStylesheet(st, d, params);
	xmlChar *o = NULL; int n = 0;
	xsltSaveResultToString(&o, &n, r, st);
	printf("versions %d %s %d\n%s", xsltLibxsltVersion, exsltLibraryVersion, n, o);
	return 0;
}
