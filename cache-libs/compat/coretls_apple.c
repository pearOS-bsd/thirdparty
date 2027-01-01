/* Names Apple's libcoretls exports that coreTLS-167 does not have.  get/set read and write one int of the handshake
 * object (observed on macOS 26.7.2); create_for_caller also takes a name for diagnostics, which this build does not log.
 * SPDX-License-Identifier: BSD-2-Clause */
#include <tls_handshake.h>
#include "tls_handshake_priv.h"

__attribute__((visibility("default"))) int tls_handshake_get_session_warning(tls_handshake_t h) { return h->sessionWarning; }
__attribute__((visibility("default"))) int tls_handshake_set_session_warning(tls_handshake_t h, int warning)
{
	h->sessionWarning = warning;
	return 0;
}
__attribute__((visibility("default"))) tls_handshake_t tls_handshake_create_for_caller(bool dtls, bool server, const char *caller)
{
	(void)caller;
	return tls_handshake_create(dtls, server);
}
