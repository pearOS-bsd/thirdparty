/* The one private xpc call coreTLS uses. SPDX-License-Identifier: BSD-2-Clause */
#pragma once
#include <xpc/xpc.h>
xpc_object_t xpc_create_from_plist(const void *data, size_t length);
