/*
 * _nc_env_access(): Apple's libncurses exports it although its configuration
 * (USE_ROOT_ENVIRON) leaves it out of ncurses' access.c.  Measured on macOS 26.7.2:
 * it answers 1 for an ordinary user and for root, so only set-id programs are refused.
 * SPDX-License-Identifier: BSD-2-Clause
 */
#include <unistd.h>

int _nc_env_access(void);

int
_nc_env_access(void)
{
	return !issetugid();
}
