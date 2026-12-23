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

Headers only, at build time: apple-oss-distributions/xnu `xnu-12377.121.6` (APSL 2.0),
CommonCrypto `CommonCrypto-600035` (APSL 2.0), ICU `ICU-76142.5.1.200` (Unicode licence).
`compat/quarantine.h` comes from our own `libsystem` shim.
