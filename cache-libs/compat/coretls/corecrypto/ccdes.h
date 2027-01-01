/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/ccmode.h>
const struct ccmode_cbc *ccdes3_cbc_encrypt_mode(void), *ccdes3_cbc_decrypt_mode(void);
