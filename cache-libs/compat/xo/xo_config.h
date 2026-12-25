/* SPDX-License-Identifier: BSD-2-Clause
 * pearOS: the configuration libxo's configure script would write on macOS.  Apple's
 * libxo links libSystem only, so no libutil (humanize_number) and no gettext. */
#define LIBXO_VERSION "1.6.0"
#define LIBXO_VERSION_EXTRA ""
#define XO_ENCODERDIR "/usr/lib/libxo/encoder"
#define HAVE_CTYPE_H 1
#define HAVE_DLFCN_H 1
#define HAVE_ERRNO_H 1
#define HAVE_GCC 4
#define HAVE_GETPROGNAME 1
#define HAVE_LANGINFO_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SUN_LEN 1
#define HAVE_SYSCTLBYNAME 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_SYS_SYSCTL_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_THREAD_LOCAL THREAD_LOCAL_before
#define HAVE_UNISTD_H 1
#define HAVE_WCHAR_H 1
#define HAVE_WCTYPE_H 1
