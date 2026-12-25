/* SPDX-License-Identifier: BSD-2-Clause
 * pearOS: os_assert() for the sources that include <os/assumes.h> (Libc's header is not
 * in the SDK). */
#ifndef PEAR_OS_ASSUMES_H
#define PEAR_OS_ASSUMES_H
#include <stdlib.h>
#define os_assert(x) (__builtin_expect(!!(x), 1) ? (void)0 : abort())
#endif
