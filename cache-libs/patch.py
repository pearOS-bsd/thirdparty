#!/usr/bin/env python3
# Behaviour of Apple's libraries that the public sources do not have.
# usage: patch.py NAME IN OUT ; each replacement must match exactly once (or the count given).
# nghttp2: nghttp2_option_set_no_http_semantics, read from Apple's libapple_nghttp2
# (disassembly): together with no_http_messaging a client may receive request HEADERS
# and answer them, and a server may open a request stream with submit_headers.
# SPDX-License-Identifier: BSD-2-Clause
import sys

SYM = "(session->opt_flags & 0x84) == 0x84"

PATCHES = {
  # Apple's EVP AES-GCM (measured on macOS 26.7.2) refuses an IV given to EVP_*Init:
  # only EVP_CTRL_GCM_IV_GEN / SET_IV_INV make the context usable.
  "e_aes.c": [
    ("CRYPTO_gcm128_setiv(&gctx->gcm, iv, gctx->ivlen);\n\t\t\tgctx->iv_set = 1;\n",
     "CRYPTO_gcm128_setiv(&gctx->gcm, iv, gctx->ivlen);\n\t\t\tgctx->iv_set = (iv == gctx->iv && gctx->iv_set);\n", 2),
    ("gctx->iv_set = 1;\n\t\tgctx->iv_gen = 0;", "gctx->iv_set = 0;\n\t\tgctx->iv_gen = 0;", 2),
  ],
  "sqlite3.c": [
    # PRAGMA synchronous right after journal_mode=wal answers the WAL default (1), not 2
    ("returnSingleInt(v, pDb->safety_level-1);",
     "returnSingleInt(v, (!pDb->bSyncSet && pDb->pBt!=0 &&\n"
     "          sqlite3PagerGetJournalMode(sqlite3BtreePager(pDb->pBt))==PAGER_JOURNALMODE_WAL)\n"
     "          ? SQLITE_DEFAULT_WAL_SYNCHRONOUS : pDb->safety_level-1);"),
  ],
  # coreTLS calls corecrypto functions that only Apple's private headers have
  # (CCDH_GP_PRIME and friends, cczp_init, ccdh_compute_key); the same work through names
  # libcorecrypto exports.
  "sslCrypto.c": [
    ("    CCDH_GP_N(gp) = n;\n"
     "    require_noerr(ortn=ccn_read_uint(n, CCDH_GP_PRIME(gp), prime->length, prime->data), errOut);\n"
     "    cczp_init(CCDH_GP_ZP(gp));\n"
     "    CCDH_GP_L(gp) = 0;\n"
     "    require_noerr(ortn=ccn_read_uint(n, CCDH_GP_G(gp),generator->length, generator->data), errOut);\n",
     "    require_noerr(ortn=ccdh_init_gp_from_bytes(gp, n, prime->length, prime->data,\n"
     "        generator->length, generator->data, 0, NULL, 0), errOut);\n"),
    ("    require_noerr(ccdh_compute_key(dhKey, pubKey, r), errOut);\n\n"
     "    ccn_write_uint(n, r, &preMasterSecret->length, preMasterSecret->data);\n"
     "    size_t out_size = ccn_write_uint_size(n, r);\n"
     "    if(out_size < preMasterSecret->length)\n"
     "        preMasterSecret->length=out_size;\n",
     "    size_t zlen = len;\n"
     "    require_noerr(ccdh_compute_shared_secret(dhKey, pubKey, &zlen, (uint8_t *)r, ccrng(NULL)), errOut);\n"
     "    /* RFC 5246 8.1.2: leading zero bytes are not part of the premaster secret */\n"
     "    const uint8_t *z = (const uint8_t *)r;\n"
     "    while (zlen > 1 && !*z) { z++; zlen--; }\n"
     "    memcpy(preMasterSecret->data, z, zlen);\n"
     "    preMasterSecret->length = zlen;\n"),
  ],
  # Apple's internal SDK lacks these SSL error codes in SecBase.h; the public one has them.
  "tls_handshake_priv.h": [
    ("enum {\n    errSSLSuccess", "#include <Security/SecBase.h>\n"
     "enum { errSSLSuccess = 0, errSSLUnimplemented = -4, errSSLParam = -50, errSSLAllocate = -108 };\n#if 0\nenum {\n    errSSLSuccess"),
    ("/* weak ephemeral dh key  */\n\n};\n", "/* weak ephemeral dh key  */\n\n};\n#endif\n"),
    # Apple's newer coreTLS keeps a warning for the session (compat/coretls_apple.c)
    ("    bool                advanceHandshake;", "    int                 sessionWarning;\n    bool                advanceHandshake;"),
  ],
  "nghttp2_option.h": [
    ("  NGHTTP2_OPT_NO_AUTO_WINDOW_UPDATE = 1,",
     "#define NGHTTP2_OPT_NO_HTTP_SEMANTICS 0x80000000u\n  NGHTTP2_OPT_NO_AUTO_WINDOW_UPDATE = 1,"),
    ("  uint32_t opt_set_mask;", "  uint32_t opt_set_mask;\n  int no_http_semantics;"),
  ],
  "nghttp2_option.c": [
    ("void nghttp2_option_set_no_http_messaging(nghttp2_option *option, int val) {",
     "__attribute__((visibility(\"default\")))\n"
     "void nghttp2_option_set_no_http_semantics(nghttp2_option *option, int val) {\n"
     "  option->opt_set_mask |= NGHTTP2_OPT_NO_HTTP_SEMANTICS;\n"
     "  option->no_http_semantics = val;\n}\n\n"
     "void nghttp2_option_set_no_http_messaging(nghttp2_option *option, int val) {"),
  ],
  "nghttp2_session.c": [
    ("    if (option->opt_set_mask & NGHTTP2_OPT_USER_RECV_EXT_TYPES) {",
     "    if ((option->opt_set_mask & NGHTTP2_OPT_NO_HTTP_SEMANTICS) &&\n"
     "        option->no_http_semantics) {\n"
     "      (*session_ptr)->opt_flags |= 0x80;\n    }\n\n"
     "    if (option->opt_set_mask & NGHTTP2_OPT_USER_RECV_EXT_TYPES) {"),
    # a client may answer a stream the server opened
    ("""  assert(stream);
  if (!session->server) {
    return NGHTTP2_ERR_PROTO;
  }
  if (nghttp2_session_is_my_stream_id(session, stream->stream_id)) {""",
     """  assert(stream);
  if (!session->server && !(""" + SYM + """)) {
    return NGHTTP2_ERR_PROTO;
  }
  if (nghttp2_session_is_my_stream_id(session, stream->stream_id)) {"""),
    # ... and take request HEADERS from it
    ("""  if (!session->server) {
    if (session_detect_idle_stream(session, frame->hd.stream_id)) {""",
     """  if (!session->server && !(""" + SYM + """)) {
    if (session_detect_idle_stream(session, frame->hd.stream_id)) {"""),
    ("  assert(session->server);\n\n  if (!session_is_new_peer_stream_id(",
     "  if (!session_is_new_peer_stream_id("),
  ],
  "nghttp2_submit.c": [
    ("""  if (stream_id == -1) {
    if (session->server) {
      return NGHTTP2_ERR_PROTO;
    }
  } else if (stream_id <= 0) {""",
     """  if (stream_id == -1) {
    if (session->server && !(""" + SYM + """)) {
      return NGHTTP2_ERR_PROTO;
    }
  } else if (stream_id <= 0) {"""),
  ],
}

text = open(sys.argv[2]).read()
for patch in PATCHES[sys.argv[1]]:
    old, new, count = patch if len(patch) == 3 else (*patch, 1)
    if text.count(old) != count:
        sys.exit("patch.py %s: %d matches of %r" % (sys.argv[1], text.count(old), old))
    text = text.replace(old, new)
open(sys.argv[3], "w").write(text)
