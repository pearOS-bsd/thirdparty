/*
 * Two names Apple's libcups exports that cups-522.4's sources do not define, written from
 * the behaviour of the macOS 26.7.2 library (disassembly).
 * SPDX-License-Identifier: BSD-2-Clause
 */
#include <string.h>
#include <os/log.h>
#include <cups/cups.h>
#include <cups/http.h>

extern const char *_cupsMessageLookup(cups_array_t *a, const char *m);
const char *_cupsSanitizedMessageLookup(cups_array_t *a, const char *m);
http_uri_status_t httpSchemeFromURI(const char *uri, char *scheme, int schemelen);

/* A translation that contains CR or LF is not used: the key is returned instead. */
const char *
_cupsSanitizedMessageLookup(cups_array_t *a, const char *m)
{
	const char *s = _cupsMessageLookup(a, m);

	if (s == NULL)
		return m;
	if (strpbrk(s, "\r\n") != NULL) {
		os_log_error(OS_LOG_DEFAULT, "%s: Rejecting key %s that contains CRLF", __func__, m);
		return m;
	}
	return s;
}

/* The scheme part of a URI, as httpSeparateURI() would take it. */
http_uri_status_t
httpSchemeFromURI(const char *uri, char *scheme, int schemelen)
{
	static const char valid[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-.";
	char *p, *end;
	char c;

	if (uri == NULL || *uri == '\0' || scheme == NULL || schemelen <= 0)
		return HTTP_URI_STATUS_BAD_ARGUMENTS;
	*scheme = '\0';
	if (*uri == '/') {
		strlcpy(scheme, uri[1] == '/' ? "ipp" : "file", (size_t)schemelen);
		return HTTP_URI_STATUS_MISSING_SCHEME;
	}
	p = scheme;
	end = scheme + schemelen - 1;
	for (c = *uri++; c != '\0' && c != ':' && p < end && memchr(valid, c, sizeof(valid)) != NULL; c = *uri++)
		*p++ = c;
	*p = '\0';
	if (uri[-1] != ':' || *scheme == '\0' || *scheme == '.')
		return HTTP_URI_STATUS_BAD_SCHEME;
	return HTTP_URI_STATUS_OK;
}
