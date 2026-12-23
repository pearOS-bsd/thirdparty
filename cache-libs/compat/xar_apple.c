/*
 * Names Apple's libxar exports that xar-503's sources do not define.
 * xar_file_detach() is written from the macOS 26.7.2 library (disassembly of
 * _xar_file_detach): unlink the file from its parent's children, or from the
 * archive's top level files, without freeing it.
 * SPDX-License-Identifier: BSD-2-Clause
 */
#include <stddef.h>
#include <xar/xar.h>
#include "archive.h"
#include "filetree.h"

void xar_file_detach(xar_t x, xar_file_t f);
const unsigned char xar_1VersionString[] = "@(#)PROGRAM:xar.1  PROJECT:xar-503\n";
const double xar_1VersionNumber = 503.;

void
xar_file_detach(xar_t x, xar_file_t f)
{
	struct __xar_file_t *file = (struct __xar_file_t *)f, *parent, *i;
	const struct __xar_file_t **head;

	if (file == NULL)
		return;
	parent = (struct __xar_file_t *)file->parent;
	if (parent != NULL)
		head = &parent->children;
	else if (x != NULL)
		head = (const struct __xar_file_t **)&XAR(x)->files;
	else
		return;
	if (*head == file) {
		*head = file->next;
	} else {
		for (i = (struct __xar_file_t *)*head; i != NULL; i = (struct __xar_file_t *)i->next) {
			if (i->next == file) {
				i->next = file->next;
				break;
			}
		}
	}
	file->next = NULL;
}
