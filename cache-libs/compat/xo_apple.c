/* SPDX-License-Identifier: BSD-2-Clause
 * pearOS: xo_error_hv() is declared by libxo 1.6.0 but not defined; Apple's libxo
 * exports it.  Its disassembly (macOS 26.7.2) is a tail call of xo_errorn_hv with 0
 * for need_newline. */
#include <stdarg.h>
#include <libxo/xo.h>

void xo_errorn_hv(xo_handle_t *xop, int need_newline, const char *fmt, va_list vap);

void
xo_error_hv(xo_handle_t *xop, const char *fmt, va_list vap)
{
	xo_errorn_hv(xop, 0, fmt, vap);
}
