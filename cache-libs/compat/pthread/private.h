/*
 * The one call of libpthread's private header that libarchive makes.
 * SPDX-License-Identifier: BSD-2-Clause
 */
extern int pthread_fchdir_np(int fd);
