/* SPDX-License-Identifier: BSD-2-Clause */
/* Written for pearOS from the callers (coreTLS) and pearOS's libcorecrypto; no Apple corecrypto header is used. */
#pragma once
#include <corecrypto/ccmode.h>
const struct ccmode_cbc *ccaes_cbc_encrypt_mode(void), *ccaes_cbc_decrypt_mode(void);
const struct ccmode_gcm *ccaes_gcm_encrypt_mode(void), *ccaes_gcm_decrypt_mode(void);
