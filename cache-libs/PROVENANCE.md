# Where the sources come from

Nothing is copied into this repository: `build.sh` fetches the pinned release into the
work directory and refuses any other revision.  `exports/*.exp` hold only symbol names
(`dyld_info -exports` on macOS 26.7.2).

| library | source | tag / version | commit or SHA-256 | licence |
|---|---|---|---|---|
| libz.1 | apple-oss-distributions/zlib | zlib-100.120.1 | 3dbd11404a18ac1d6ed3ca9c1d6a01d049bf8674 | zlib |
| libbz2.1.0 | apple-oss-distributions/bzip2 | bzip2-49 | 431bf04043f1ff03fd2eeb5cb6fb7ccfceb12520 | bzip2 (BSD style) |
| libexpat.1 | apple-oss-distributions/expat | expat-47 | 9501ef3f779596769da7bec536cd651f0d0e070d | MIT |
| liblzma.5 | tukaani-project/xz release | 5.4.3 | 1c382e0bc2e4e0af58398a903dd62fff7e510171d2de47a1ebe06d1528e9b7e9 | 0BSD / public domain (liblzma) |
| libsqlite3 | sqlite.org release | 3.51.0 | 42e26dfdd96aa2e6b1b1be5c88b0887f9959093f650d693cb02eb9c36d146ca5 | public domain |
| libffi | apple-oss-distributions/libffi | libffi-40 | 72e95a49029b75b2a0de094477f8410a32013c87 | MIT |
| libncurses, libform, libmenu, libpanel | apple-oss-distributions/ncurses | ncurses-79 | 1d2f7b26157890a542d967be0d1236e7a97f8f5b | MIT (X11) |
| libedit.3 | apple-oss-distributions/libedit | libedit-65 | 6e1e17138f87866e5605c809019d7d0c30801fe9 | BSD-3 |
| libxml2.2 | apple-oss-distributions/libxml2 | libxml2-39.10 | 4a38cab210b7f915ffde8db164d2812263564342 | MIT |
| libxslt.1, libexslt.0 | apple-oss-distributions/libxslt | libxslt-21.13 | 85153e309238f638a9f7448072cd77376434e181 | MIT |
| libarchive.2 | apple-oss-distributions/libarchive | libarchive-167.120.3 | bd801c53e444038cf4bfed8318033e3b5cbce341 | BSD-2 (see its COPYING) |
| libxar.1 | apple-oss-distributions/xar | xar-503 | 3efbc308e3699a4ab8258fd769f5853bae91a2dc | BSD-3 |
| libpcap.A | apple-oss-distributions/libpcap | libpcap-146 | aa560f1fd969af63ebfb182fa33373d1d2549de5 | BSD-3 |
| libutil | apple-oss-distributions/libutil | libutil-73 | 0f4264d617b0a94d8905521fa444e2aa215f0a4d | BSD |
| libpcre.0, libpcreposix.0, libpcre2-8.0, libpcre2-posix.3 | apple-oss-distributions/pcre | pcre-21 | e8f9aec0843602cd4283570daa5caac7c35bc724 | BSD |
| libapple_nghttp2 | nghttp2 release | 1.68.1 | ceb434c1f9dfe2a9d305b6b797786fb9227484dfa88508d14ca1c50263db55d3 | MIT |
| libcmark-gfm | swiftlang/swift-cmark, branch gfm | 0.29.0.gfm.13 | 437611671145d47e6d9679761b8a5987766f4ae5 | BSD-2 |
| libbsm.0 | apple-oss-distributions/OpenBSM | OpenBSM-21 | bb0681420e99d447f466ba70d38589213bb69fea | BSD-3 |
| libpam.2 | apple-oss-distributions/OpenPAM | OpenPAM-35 | 4109ed3e83de0ff27e0e5b8a2be9cf911ffda483 | BSD-3 |
| libcrypto.46, libssl.48 | LibreSSL release (openbsd.org) | 3.3.6 | 3f28849365e1190db2baf9014ff9686012c25b1ca6df8b3a085f789e24fe4b9a | OpenSSL / ISC |
| libmecab | taku910/mecab | 0.996 | 61b90ba6e669dc2d7d533d4a80d206f3b31d52b1 | BSD (of its three) |
| libcoretls, libcoretls_cfhelpers | apple-oss-distributions/coretls (lib, coretls_cfhelpers) | coreTLS-167 | 0e31699de32c98122ded49d0fd2f2cd37b704324 | APSL-2.0 |
| libmd | apple-oss-distributions/libmd | libmd-7 | 284a3c2082134e5edf694197e07c6c74f7e45768 | BSD / Beerware; sha0c.c is SSLeay |
| libxo | Juniper/libxo (Apple publishes none) | 1.6.0 | eb95553147d020b8e1bd04797e757cb1fc8f787f | BSD-2 |
| libsbuf | freebsd/freebsd-src `sys/kern/subr_sbuf.c`, `subr_prf.c`, `sys/sys/sbuf.h` | release/14.0.0 | SHA-256 in `build.sh` | BSD-2 |
| libipsec.A | apple-oss-distributions/ipsec (`ipsec-tools/libipsec`) | ipsec-1125 | 40d0e7aa01326d93716d58f4545795d270115779 | BSD-3 (KAME) |
| libiconv.2, libcharset.1, i18n modules, libresolv.9 | pearOS-bsd/libsystem (`src/libiconv`, `src/libresolv`, Apple's sources in its `upstream/`) | `LIBSYSTEM_COMMIT` in `build.sh` | as above | BSD |
| intarray, csv in libsqlite3 | sqlite/sqlite | version-3.51.0 | sqlite-ext.sha256 | public domain |
| libcups.2 | apple-oss-distributions/cups | cups-522.4 | 1ad81db3e0d8d58e4059316b7901622c186f4970 | Apache 2.0 with exceptions |
| libcurl.4 | apple-oss-distributions/curl | curl-166.0.0.0.1 | 5bd44caa14c16b8fcc2274537b0f51884b23af36 | curl (MIT style) |

coreTLS: not every file of Apple's release carries the APSL notice (for example
`lib/tls_record.c`, `lib/tls_handshake.c`: an Apple copyright line only), so the sources are
fetched like the others and not copied into this repository.  corecrypto's headers are private:
`compat/coretls/corecrypto` declares, in our own words, the part of the ABI coreTLS uses (from
the calls in coreTLS and from pearOS's libcorecrypto; no Apple header was used).

Headers only, at build time: apple-oss-distributions/xnu `xnu-12377.121.6` (APSL 2.0),
CommonCrypto `CommonCrypto-600035` (APSL 2.0), ICU `ICU-76142.5.1.200` (Unicode licence).
`compat/quarantine.h` comes from our own `libsystem` shim.

`patch.py` changes upstream sources at build time (never the pinned source itself) where Apple's
libraries behave differently: `PRAGMA synchronous` in WAL mode (SQLite), `no_http_semantics`
(nghttp2), an AES-GCM IV given to `EVP_*Init` (LibreSSL).  In coreTLS it swaps the calls that
exist only in Apple's private corecrypto headers (DH group and shared secret) for exported ones
and drops SSL error codes that the public SDK already has.  `compat/coretls/` holds our own
declarations of the Security calls coreTLS uses that the public SDK does not list.
