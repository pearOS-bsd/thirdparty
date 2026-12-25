/* SPDX-License-Identifier: BSD-2-Clause
 * pearOS: macOS names FreeBSD's userland sbuf(9) "usbuf" (<usbuf.h> of the SDK).
 * The names are those of the export list of Apple's libsbuf.dylib. */
#include <sys/cdefs.h>
#include <sys/types.h>
#include <stdarg.h>
/* what FreeBSD's userland headers give subr_sbuf.c and Darwin's do not */
#ifndef __va_list
#define __va_list va_list
#endif
#ifndef __predict_false
#define __predict_false(x) __builtin_expect((x), 0)
#define __predict_true(x) __builtin_expect((x), 1)
#endif
#ifndef roundup2
#define roundup2(x, y) (((x) + ((y) - 1)) & (~((y) - 1)))
#endif
#define sbuf usbuf
#define sbuf_bcat usbuf_bcat
#define sbuf_bcpy usbuf_bcpy
#define sbuf_cat usbuf_cat
#define sbuf_clear usbuf_clear
#define sbuf_clear_flags usbuf_clear_flags
#define sbuf_count_drain usbuf_count_drain
#define sbuf_cpy usbuf_cpy
#define sbuf_data usbuf_data
#define sbuf_delete usbuf_delete
#define sbuf_done usbuf_done
#define sbuf_drain usbuf_drain
#define sbuf_end_section usbuf_end_section
#define sbuf_error usbuf_error
#define sbuf_finish usbuf_finish
#define sbuf_get_flags usbuf_get_flags
#define sbuf_hexdump usbuf_hexdump
#define sbuf_len usbuf_len
#define sbuf_new usbuf_new
#define sbuf_nl_terminate usbuf_nl_terminate
#define sbuf_printf usbuf_printf
#define sbuf_printf_drain usbuf_printf_drain
#define sbuf_putbuf usbuf_putbuf
#define sbuf_putc usbuf_putc
#define sbuf_set_drain usbuf_set_drain
#define sbuf_set_flags usbuf_set_flags
#define sbuf_setpos usbuf_setpos
#define sbuf_start_section usbuf_start_section
#define sbuf_trim usbuf_trim
#define sbuf_vprintf usbuf_vprintf
