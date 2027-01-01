#!/bin/sh
# Build the open-source libraries that macOS keeps in the dyld shared cache, with Apple's
# install names and export lists, from the sources Apple publishes (or upstream's release
# where Apple publishes none).  Runs on macOS with the command line tools.
#
#   sh build.sh WORK [name...]        default: every library, in dependency order
#
# Output: WORK/dst/usr/lib/*.dylib, licences in WORK/dst/usr/share/doc/cache-libs,
# export coverage in WORK/report/*.summary and *.missing.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
[ $# -ge 1 ] || { echo "usage: sh build.sh WORK [name...]" >&2; exit 2; }
mkdir -p "$1"
WORK=$(cd "$1" && pwd)
shift
DST=$WORK/dst
mkdir -p "$WORK/src" "$WORK/obj" "$DST/usr/lib" "$DST/usr/share/doc/cache-libs"
. "$HERE/lib.sh"

licence() { cp "$2" "$DST/usr/share/doc/cache-libs/$1.LICENSE" || die "no licence file: $2"; }

# pbx OBJDIR "FLAGS" PROJECT TARGET: compile the sources Apple's Xcode target lists.
pbx() {
	od=$1; fl=$2
	mkdir -p "$od"
	python3 "$HERE/pbxfiles.py" "$3" "$4" > "$od.files" || die "cannot read $3 $4"
	[ -s "$od.files" ] || die "no sources in $3 $4"
	while IFS="$(printf '\t')" read -r f pf; do
		case $f in *.h|*.exp|*.3|*.in) continue ;; esac
		cc_all "$od" "$fl $pf" "$f"
	done < "$od.files"
}

b_zlib() {
	apple_src zlib zlib-100.120.1 3dbd11404a18ac1d6ed3ca9c1d6a01d049bf8674
	xnu_header i386/cpu_capabilities.h
	xnu_header machine/cpu_capabilities.h
	printf '#ifndef __ASSEMBLER__\n#include <simd/packed.h>\n#include "%s/zlib/zlib.h"\n#include "%s/AddOn/zopt_defs.h"\n#endif\n' "$S" "$S" > "$WORK/obj/zlib-compat.h"
	pbx "$WORK/obj/zlib" "-DPRIVATE -I$WORK/xnu/System -I$WORK/xnu -include $WORK/obj/zlib-compat.h -DUSE_MMAP -DVEC_OPTIMIZE -DINFFAST_OPT -Wno-implicit-function-declaration -DNDEBUG=1 -DZ_ALLOC_WRAPPER=0 -I$S/zlib -I$S/AddOn" "$S/zlib.xcodeproj" libz
	link libz.1 "$WORK/obj/zlib" 1.2.12 1.0.0
	alias_lib libz.1 libz
	sed -n '/^ *Copyright notice/,$p' "$S/zlib/README" > "$DST/usr/share/doc/cache-libs/zlib.LICENSE"
}

b_bzip2() {
	apple_src bzip2 bzip2-49 431bf04043f1ff03fd2eeb5cb6fb7ccfceb12520
	xnu_header i386/cpu_capabilities.h
	xnu_header machine/cpu_capabilities.h
	pbx "$WORK/obj/bzip2" "-DPRIVATE -I$S/bzip2 -I$WORK/xnu/System -I$WORK/xnu" "$S/bzip2.xcodeproj" libbz2.dylib
	link libbz2.1.0 "$WORK/obj/bzip2" 1.0.8 1.0.0
	alias_lib libbz2.1.0 libbz2
	alias_lib libbz2.1.0 libbz2.1.0.8
	licence bzip2 "$S/bzip2/LICENSE"
}

b_expat() {
	apple_src expat expat-47 9501ef3f779596769da7bec536cd651f0d0e070d
	pbx "$WORK/obj/expat" "-DXML_ENABLE_VISIBILITY=1 -I$S -I$S/expat -I$S/expat/lib" "$S/expat.xcodeproj" expat
	link libexpat.1 "$WORK/obj/expat" 8 7
	alias_lib libexpat.1 libexpat
	licence expat "$S/expat/COPYING"
}

# xz: Apple publishes no source; upstream's release of the version the Mac reports
# (lzma_version_string() = 5.4.3), 0BSD / public domain for liblzma.
b_xz() {
	tar_src xz https://github.com/tukaani-project/xz/releases/download/v5.4.3/xz-5.4.3.tar.gz \
		1c382e0bc2e4e0af58398a903dd62fff7e510171d2de47a1ebe06d1528e9b7e9
	od=$WORK/obj/xz; rm -rf "$od"; mkdir -p "$od/build"
	(cd "$od/build" && "$S/configure" CC="$CC" CFLAGS="$BASEFLAGS -Os" --disable-static --enable-shared \
		--disable-xz --disable-xzdec --disable-lzmadec --disable-lzmainfo --disable-scripts --disable-doc --disable-nls \
		> configure.log 2>&1 && make -j"$JOBS" -C src/liblzma > make.log 2>&1) || die "xz build failed ($od/build)"
	cp "$od"/build/src/liblzma/.libs/*.o "$od/"
	link liblzma.5 "$od" 6.3 6
	alias_lib liblzma.5 liblzma
	licence xz "$S/COPYING"
}

# SQLite: Apple publishes no source; the upstream amalgamation of the version the Mac
# reports, with the compile options sqlite3_compileoption_get() lists there (not
# ENABLE_SQLLOG, whose plug-in is outside the amalgamation).
b_sqlite() {
	tar_src sqlite https://www.sqlite.org/2025/sqlite-autoconf-3510000.tar.gz \
		42e26dfdd96aa2e6b1b1be5c88b0887f9959093f650d693cb02eb9c36d146ca5
	fl0="-DSQLITE_DEFAULT_CACHE_SIZE=2000 -DSQLITE_DEFAULT_CKPTFULLFSYNC=1 -DSQLITE_DEFAULT_FILE_FORMAT=4"
	fl0="$fl0 -DSQLITE_DEFAULT_JOURNAL_SIZE_LIMIT=32768 -DSQLITE_DEFAULT_LOOKASIDE=1200,102 -DSQLITE_DEFAULT_MEMSTATUS=0"
	fl0="$fl0 -DSQLITE_DEFAULT_PAGE_SIZE=4096 -DSQLITE_DEFAULT_PCACHE_INITSZ=20 -DSQLITE_FAST_SECURE_DELETE -DSQLITE_DEFAULT_LEGACY_ALTER_TABLE"
	fl0="$fl0 -DSQLITE_DEFAULT_SYNCHRONOUS=2 -DSQLITE_DEFAULT_WAL_SYNCHRONOUS=1 -DSQLITE_MAX_ATTACHED=10"
	fl0="$fl0 -DSQLITE_MAX_LENGTH=2147483645 -DSQLITE_MAX_VARIABLE_NUMBER=500000 -DSQLITE_MAX_MMAP_SIZE=1073741824"
	fl0="$fl0 -DSQLITE_MALLOC_SOFT_LIMIT=1024 -DSQLITE_STMTJRNL_SPILL=131072 -DSQLITE_TEMP_STORE=1 -DSQLITE_THREADSAFE=2"
	for o in ENABLE_API_ARMOR ENABLE_BYTECODE_VTAB ENABLE_COLUMN_METADATA ENABLE_DBSTAT_VTAB ENABLE_FTS3 \
		ENABLE_FTS3_PARENTHESIS ENABLE_FTS3_TOKENIZER ENABLE_FTS4 ENABLE_FTS5 ENABLE_LOCKING_STYLE=1 \
		ENABLE_MATH_FUNCTIONS ENABLE_NORMALIZE ENABLE_PREUPDATE_HOOK ENABLE_RTREE ENABLE_SESSION \
		ENABLE_SNAPSHOT ENABLE_STMT_SCANSTATUS ENABLE_UNKNOWN_SQL_FUNCTION \
		ENABLE_UPDATE_DELETE_LIMIT OMIT_AUTORESET OMIT_LOAD_EXTENSION SYSTEM_MALLOC USE_URI; do
		fl0="$fl0 -DSQLITE_$o"
	done
	# intarray and csv are in SQLite's source tree, outside the amalgamation (both public domain)
	mkdir -p "$WORK/obj/sqlite.ext"
	for f in src/test_intarray.c src/test_intarray.h ext/misc/csv.c; do
		curl -fsSL --retry 3 --connect-timeout 30 --max-time 600 --speed-limit 1000 --speed-time 60 -o "$WORK/obj/sqlite.ext/$(basename $f)" "https://raw.githubusercontent.com/sqlite/sqlite/version-3.51.0/$f" || die "no $f"
	done
	(cd "$WORK/obj/sqlite.ext" && shasum -a 256 -c "$HERE/sqlite-ext.sha256" >/dev/null) || die "sqlite extension sources differ"
	rm -rf "$WORK/obj/sqlite"; mkdir -p "$WORK/obj/sqlite"
	# Apple answers PRAGMA synchronous with the WAL default as soon as the journal is in WAL mode
	python3 "$HERE/patch.py" sqlite3.c "$S/sqlite3.c" "$WORK/obj/sqlite/sqlite3.c" || die "sqlite patch failed"
	cc_all "$WORK/obj/sqlite" "$fl0 -fblocks -DSQLITE_ENABLE_CARRAY -I$WORK/obj/sqlite -I$S -I$WORK/obj/sqlite.ext" "$HERE/compat/sqlite_apple.c"
	cc_all "$WORK/obj/sqlite" "-DSQLITE_CORE -I$S" "$WORK/obj/sqlite.ext/csv.c"
	link libsqlite3 "$WORK/obj/sqlite" 382 9.0.0
	echo "SQLite is in the public domain: https://www.sqlite.org/copyright.html" > "$DST/usr/share/doc/cache-libs/sqlite.LICENSE"
}

b_libffi() {
	apple_src libffi libffi-40 72e95a49029b75b2a0de094477f8410a32013c87
	# the header names "iosmac", an internal spelling the public SDK does not know
	printf '#include <os/availability.h>\n#undef API_AVAILABLE\n#define API_AVAILABLE(...)\n#undef SPI_AVAILABLE\n#define SPI_AVAILABLE(...)\n#undef API_DEPRECATED\n#define API_DEPRECATED(...)\n#undef SPI_DEPRECATED\n#define SPI_DEPRECATED(...)\n' > "$WORK/obj/ffi-compat.h"
	pbx "$WORK/obj/libffi" "-include $WORK/obj/ffi-compat.h -I$S/darwin/include -I$S/include -I$S/src -I$S/src/x86" "$S/libffi.xcodeproj" libffi
	link libffi "$WORK/obj/libffi" 40 1
	licence libffi "$S/LICENSE"
}

b_ncurses() {
	apple_src ncurses ncurses-79 1d2f7b26157890a542d967be0d1236e7a97f8f5b
	fl0="-DHAVE_CONFIG_H -D_XOPEN_SOURCE=600 -DSIGWINCH=28 -DNDEBUG -D_XOPEN_SOURCE_EXTENDED -DNCURSES_OPAQUE=0"
	fl0="$fl0 -DNCURSES_WANT_BASEABI -D_NCURSES_LIBBUILD -D_DARWIN_C_SOURCE -std=gnu99"
	fl0="$fl0 -I$S/ncurses/include -I$S/ncurses/ncurses -I$S/ncurses/ncurses/ncurses -I$S/ncurses/menu -I$S/ncurses/form -I$S/ncurses/panel"
	gen=$WORK/obj/ncurses.gen
	rm -rf "$gen"; mkdir -p "$gen"
	for sh in bootstrap_headers bootstrap_sources derived_headers derived_sources; do
		if [ $sh = derived_headers ]; then
			"$CC" $BASEFLAGS -w $fl0 -I"$gen" "$S/ncurses/ncurses/tinfo/make_keys.c" -o "$gen/make_keys" || die "make_keys"
			"$CC" $BASEFLAGS -w $fl0 -I"$gen" "$S/ncurses/ncurses/tinfo/make_hash.c" -o "$gen/make_hash" || die "make_hash"
		fi
		# the scripts ask for Apple's internal SDK
		sed 's/macosx\.internal/macosx/g' "$S/xcodescripts/$sh.sh" > "$gen/$sh.sh"
		(cd "$gen" && PROJECT_DIR="$S" BUILT_PRODUCTS_DIR="$gen" PLATFORM_NAME=macosx SDKROOT="$SDK" \
			sh "$gen/$sh.sh" > "$gen/$sh.log" 2>&1) || { tail -20 "$gen/$sh.log" >&2; die "ncurses $sh failed: $gen/$sh.log"; }
	done
	fl0="$fl0 -I$gen"
	for p in ncurses form menu panel; do
		GEN=$gen; export GEN
		pbx "$WORK/obj/$p" "$fl0" "$S/ncurses.xcodeproj" "lib$p"
	done
	cc_all "$WORK/obj/ncurses" "" "$HERE/compat/ncurses_env.c"
	link libncurses.5.4 "$WORK/obj/ncurses" 5.4 5.4
	for a in libncurses libncurses.5 libcurses libtermcap; do alias_lib libncurses.5.4 "$a"; done
	for p in form menu panel; do
		link "lib$p.5.4" "$WORK/obj/$p" 5.4 5.4 "$DST/usr/lib/libncurses.5.4.dylib"
		alias_lib "lib$p.5.4" "lib$p"
	done
	licence ncurses "$S/ncurses/README"
	# /usr/share/terminfo, as the Mac has it (hex directories): less, more, ul and everything else on curses read it
	mkdir -p "$DST/usr/share/terminfo"
	/usr/bin/tic -o "$DST/usr/share/terminfo" "$S/ncurses/misc/terminfo.src" 2>"$WORK/obj/tic.log" || { tail -5 "$WORK/obj/tic.log" >&2; die "tic"; }
	[ -f "$DST/usr/share/terminfo/78/xterm-256color" ] || die "terminfo: no 78/xterm-256color"
}

b_libedit() {
	apple_src libedit libedit-65 6e1e17138f87866e5605c809019d7d0c30801fe9
	b_need libncurses.5.4
	pbx "$WORK/obj/libedit" "-DHAVE_CONFIG_H -D_DARWIN_C_SOURCE -I$S -I$S/src -I$S/local" "$S/libedit.xcodeproj" libedit
	link libedit.3 "$WORK/obj/libedit" 3 2 "$DST/usr/lib/libncurses.5.4.dylib"
	alias_lib libedit.3 libedit
	alias_lib libedit.3 libreadline
	licence libedit "$S/src/el.c"
}

b_libxml2() {
	apple_src libxml2 libxml2-39.10 4a38cab210b7f915ffde8db164d2812263564342
	b_need libz.1
	P="$S/Pregenerated Files"
	rm -rf "$WORK/obj/libxml2.inc"; mkdir -p "$WORK/obj/libxml2.inc"
	cp -R "$P/include/." "$WORK/obj/libxml2.inc/"
	cp "$P/globalsCompat.h" "$WORK/obj/libxml2.inc/"
	cp -R "$S/libxml2/include/libxml/." "$WORK/obj/libxml2.inc/libxml/" 2>/dev/null
	cp -R "$P/include/libxml/." "$WORK/obj/libxml2.inc/libxml/"
	# ICU's headers are not in the SDK: from the release thirdparty/icu builds
	git_src icuinc ICU-76142.5.1.200 b7321cfa96c67c5985d04e0ae7fa0f5a95e29ba7 https://github.com/apple-oss-distributions/ICU.git
	mkdir -p "$WORK/obj/icu.inc/unicode"
	cp "$S"/icu/icu4c/source/common/unicode/*.h "$S"/icu/icu4c/source/i18n/unicode/*.h "$WORK/obj/icu.inc/unicode/"
	S=$WORK/src/libxml2
	pbx "$WORK/obj/libxml2" "-I$HERE/compat -I$WORK/obj/icu.inc -DU_DISABLE_RENAMING=1 -DHAVE_CONFIG_H -DNDEBUG -I$WORK/obj/libxml2.inc -I$WORK/obj/libxml2.inc/libxml -I$S/libxml2 -I$S/libxml2/include" \
		"$S/libxml2.xcodeproj" xml2
	link libxml2.2 "$WORK/obj/libxml2" 10.9.0 10.0.0 "$DST/usr/lib/libz.1.dylib" -licucore
	alias_lib libxml2.2 libxml2
	licence libxml2 "$S/libxml2/Copyright"
}

b_libxslt() {
	apple_src libxslt libxslt-21.13 85153e309238f638a9f7448072cd77376434e181
	b_need libxml2.2
	P=$WORK/obj/libxslt.inc
	rm -rf "$P"; mkdir -p "$P"
	cp -R "$S/Pregenerated Files/include/." "$P/"
	x="-I$HERE/compat -DHAVE_CONFIG_H -DNDEBUG -I$WORK/obj/libxml2.inc"
	pbx "$WORK/obj/libxslt" "$x -I$P -I$P/libxslt -I$S/libxslt" "$S/libxslt.xcodeproj" libxslt
	link libxslt.1 "$WORK/obj/libxslt" 3.26.0 3.0.0 "$DST/usr/lib/libxml2.2.dylib"
	alias_lib libxslt.1 libxslt
	pbx "$WORK/obj/libexslt" "$x -I$P -I$P/libxslt -I$P/libexslt -I$S/libxslt -I$S/libxslt/libxslt -I$S/libxslt/libexslt" "$S/libxslt.xcodeproj" libexslt
	link libexslt.0 "$WORK/obj/libexslt" 9.15.0 9.0.0 "$DST/usr/lib/libxml2.2.dylib" "$DST/usr/lib/libxslt.1.dylib"
	alias_lib libexslt.0 libexslt
	licence libxslt "$S/libxslt/Copyright"
}

b_libarchive() {
	apple_src libarchive libarchive-167.120.3 bd801c53e444038cf4bfed8318033e3b5cbce341
	for n in libz.1 libbz2.1.0 liblzma.5 libxml2.2; do b_need $n; done
	xnu_file bsd/sys/fsctl.h "$WORK/xnu/System/sys/fsctl.h"
	S=$WORK/src/libarchive
	pbx "$WORK/obj/libarchive" "-I$WORK/xnu -DHAVE_CONFIG_H -D__LIBARCHIVE_BUILD -I$HERE/compat -I$S -I$S/libarchive/libarchive -I$WORK/src/xz/src/liblzma/api -I$WORK/obj/libxml2.inc" \
		"$S/libarchive.xcodeproj" libarchive
	link libarchive.2 "$WORK/obj/libarchive" 9.2.0 9.0.0 "$DST/usr/lib/libz.1.dylib" "$DST/usr/lib/libbz2.1.0.dylib" \
		"$DST/usr/lib/liblzma.5.dylib" "$DST/usr/lib/libxml2.2.dylib" -liconv -L"$SDK/usr/lib/system" -lquarantine -framework CoreFoundation -framework Security
	alias_lib libarchive.2 libarchive
	licence libarchive "$S/libarchive/COPYING"
}

b_xar() {
	apple_src xar xar-503 3efbc308e3699a4ab8258fd769f5853bae91a2dc
	for n in libz.1 libbz2.1.0 liblzma.5 libxml2.2; do b_need $n; done
	# config.h and xar.h come from the project's configure script
	gen=$WORK/obj/xar.gen
	rm -rf "$gen"; mkdir -p "$gen"
	(cd "$gen" && "$S/xar/configure" CC="$CC" CFLAGS="$BASEFLAGS" > configure.log 2>&1) || die "xar configure failed: $gen/configure.log"
	git_src CommonCrypto CommonCrypto-600035 a0ac082c490b65585ade764511acfdbf1d97bc5e https://github.com/apple-oss-distributions/CommonCrypto.git
	mkdir -p "$gen/inc/CommonCrypto"
	cp "$S/include/Private/CommonDigestSPI.h" "$gen/inc/CommonCrypto/"
	mkdir -p "$gen/inc/xar"; cp "$gen/include/xar.h" "$gen/inc/xar/"
	S=$WORK/src/xar
	pbx "$WORK/obj/xar" "-I$gen/inc -DHAVE_CONFIG_H -D_FILE_OFFSET_BITS=64 -I$gen/include -I$S -I$S/xar/include -I$S/xar/lib -I$WORK/src/xz/src/liblzma/api -I$WORK/obj/libxml2.inc" \
		"$S/xar.xcodeproj" xarLib
	cc_all "$WORK/obj/xar" "-I$gen/include -I$gen/inc -I$S/xar/lib -I$WORK/obj/libxml2.inc" "$HERE/compat/xar_apple.c"
	link libxar.1 "$WORK/obj/xar" 1.3 1 "$DST/usr/lib/libz.1.dylib" "$DST/usr/lib/libbz2.1.0.dylib" \
		"$DST/usr/lib/libxml2.2.dylib" "$DST/usr/lib/liblzma.5.dylib"
	alias_lib libxar.1 libxar
	licence xar "$S/xar/LICENSE"
}

b_libpcap() {
	apple_src libpcap libpcap-146 aa560f1fd969af63ebfb182fa33373d1d2549de5
	# <net/pfvar.h> and <net/if_pflog.h> are in xnu, not in the SDK
	bsd_header net/pfvar.h
	bsd_header net/if_pflog.h
	bsd_header net/iptap.h
	bsd_header net/droptap.h
	bsd_header net/pktap.h
	bsd_header net/radix.h
	bsd_header net/bpf.h
	bsd_header net/bpf_private.h
	xnu_file libkern/libkern/tree.h "$WORK/xnu/bsd/libkern/tree.h"
	gen=$WORK/obj/libpcap.gen
	rm -rf "$gen"; mkdir -p "$gen"
	xcrun bison --yacc --name-prefix=pcap_ -d "$S/libpcap/grammar.y" --output-file="$gen/grammar.c" --defines="$gen/grammar.h" 2>/dev/null || die "bison"
	xcrun flex -Ppcap_ --header-file="$gen/scanner.h" --nounput -o"$gen/scanner.c" "$S/libpcap/scanner.l" || die "flex"
	cc_all "$WORK/obj/libpcap" "-DHAVE_CONFIG_H -D__APPLE_USE_RFC_3542 -DPRIVATE -I$gen -I$WORK/xnu/bsd -I$S/libpcap" "$gen/grammar.c" "$gen/scanner.c"
	pbx "$WORK/obj/libpcap" "-include $HERE/compat/pcap_private.h -I$gen -DPRIVATE -I$WORK/xnu/bsd -DHAVE_CONFIG_H -D__APPLE_USE_RFC_3542 -I$S/libpcap" "$S/libpcap.xcodeproj" libpcap
	link libpcap.A "$WORK/obj/libpcap" 1.0.0 1.0.0
	alias_lib libpcap.A libpcap
	licence libpcap "$S/libpcap/LICENSE"
}

b_libutil() {
	apple_src libutil libutil-73 0f4264d617b0a94d8905521fa444e2aa215f0a4d
	pbx "$WORK/obj/libutil" "-I$S" "$S/libutil.xcodeproj" util
	link libutil "$WORK/obj/libutil" 1.0.0 1.0.0 -lc++
	alias_lib libutil libutil1.0
	licence libutil "$S/humanize_number.c"
}

# auto_make SOURCE BUILDDIR SUBDIR [configure flags...]: configure and make, shared library only.
auto_make() {
	as=$1; ab=$2; sub=$3; shift 3
	rm -rf "$ab"; mkdir -p "$ab"
	(cd "$ab" && "$as/configure" CC="$CC" CFLAGS="$BASEFLAGS -Os" --disable-static --enable-shared \
		--disable-dependency-tracking "$@" > configure.log 2>&1 && make -j"$JOBS" -C "$sub" > make.log 2>&1) || die "build failed: $ab"
}

# Apple's pcre project holds upstream's release tarballs: PCRE 8.44 and PCRE2 10.42.
b_pcre() {
	apple_src pcre pcre-21 e8f9aec0843602cd4283570daa5caac7c35bc724
	mkdir -p "$WORK/obj/pcre.src"
	tar -C "$WORK/obj/pcre.src" -xjf "$S/pcre-8.44.tar.bz2" && tar -C "$WORK/obj/pcre.src" -xjf "$S/pcre2-10.42.tar.bz2" || die "pcre tarballs"
	P=$WORK/obj/pcre.src/pcre-8.44
	auto_make "$P" "$WORK/obj/pcre.build" . --enable-unicode-properties --disable-cpp
	mkdir -p "$WORK/obj/pcre0" "$WORK/obj/pcreposix"
	cp "$WORK"/obj/pcre.build/.libs/libpcre_la-*.o "$WORK/obj/pcre0/"
	cp "$WORK"/obj/pcre.build/.libs/libpcreposix_la-*.o "$WORK/obj/pcreposix/"
	link libpcre.0 "$WORK/obj/pcre0" 1.1 1
	alias_lib libpcre.0 libpcre
	link libpcreposix.0 "$WORK/obj/pcreposix" 1 1 "$DST/usr/lib/libpcre.0.dylib"
	alias_lib libpcreposix.0 libpcreposix
	licence pcre "$P/LICENCE"
	P=$WORK/obj/pcre.src/pcre2-10.42
	auto_make "$P" "$WORK/obj/pcre2.build" .
	mkdir -p "$WORK/obj/pcre2" "$WORK/obj/pcre2posix"
	cp "$WORK"/obj/pcre2.build/src/.libs/libpcre2_8_la-*.o "$WORK/obj/pcre2/" 2>/dev/null || cp "$WORK"/obj/pcre2.build/.libs/libpcre2_8_la-*.o "$WORK/obj/pcre2/"
	cp "$WORK"/obj/pcre2.build/src/.libs/libpcre2_posix_la-*.o "$WORK/obj/pcre2posix/" 2>/dev/null || cp "$WORK"/obj/pcre2.build/.libs/libpcre2_posix_la-*.o "$WORK/obj/pcre2posix/"
	link libpcre2-8.0 "$WORK/obj/pcre2" 12.2.0 12.0.0
	alias_lib libpcre2-8.0 libpcre2-8
	link libpcre2-posix.3 "$WORK/obj/pcre2posix" 4.4.0 4.0.0 "$DST/usr/lib/libpcre2-8.0.dylib"
	alias_lib libpcre2-posix.3 libpcre2-posix
	licence pcre2 "$P/LICENCE"
}

# nghttp2: upstream's release of the version the Mac reports (nghttp2_version() = 1.68.1).
b_nghttp2() {
	tar_src nghttp2 https://github.com/nghttp2/nghttp2/releases/download/v1.68.1/nghttp2-1.68.1.tar.gz \
		ceb434c1f9dfe2a9d305b6b797786fb9227484dfa88508d14ca1c50263db55d3
	for f in option.h option.c session.c submit.c; do
		[ -f "$S/lib/nghttp2_$f.orig" ] || cp "$S/lib/nghttp2_$f" "$S/lib/nghttp2_$f.orig"
		python3 "$HERE/patch.py" nghttp2_$f "$S/lib/nghttp2_$f.orig" "$S/lib/nghttp2_$f" || die "nghttp2 patch failed"
	done
	ac_cv_type_uid_t=yes auto_make "$S" "$WORK/obj/nghttp2.build" lib --enable-lib-only
	mkdir -p "$WORK/obj/nghttp2"; cp "$WORK"/obj/nghttp2.build/lib/.libs/*.o "$WORK/obj/nghttp2/"
	link libapple_nghttp2 "$WORK/obj/nghttp2" 1.68.1 1
	licence nghttp2 "$S/COPYING"
}

# cmark-gfm: Apple's fork (swiftlang/swift-cmark, branch gfm), which has the calls Apple added
# (node attributes, table cell spans, list marker ...).  Version 0.29.0.gfm.13 as on the Mac.
b_cmark() {
	git_src swift-cmark gfm 437611671145d47e6d9679761b8a5987766f4ae5 https://github.com/swiftlang/swift-cmark.git
	od=$WORK/obj/cmark; rm -rf "$od"
	for f in "$S"/src/*.c "$S"/extensions/*.c; do
		case $f in */src/main.c) continue ;; esac
		cc_all "$od" "-DCMARK_THREADING -I$S/src/include -I$S/src -I$S/extensions/include -I$S/extensions" "$f"
	done
	link libcmark-gfm "$od" 1.0.0 1.0.0
	licence cmark-gfm "$S/COPYING"
}

b_libbsm() {
	apple_src OpenBSM OpenBSM-21 bb0681420e99d447f466ba70d38589213bb69fea
	ob=$S/openbsm
	f_bsm="-DHAVE_CONFIG_H -D__APPLE_API_PRIVATE -I$ob -I$ob/libbsm -I$ob/sys"
	pbx "$WORK/obj/libbsm" "$f_bsm" "$S/OpenBSM.xcodeproj" bsm.0
	# bsm_audit.c and bsm_io.c are built inside compat/bsm_apple.c, which adds the calls that need their internals
	rm -f "$WORK/obj/libbsm/bsm_audit.o" "$WORK/obj/libbsm/bsm_io.o"
	for part in AUDIT IO; do
		"$CC" $BASEFLAGS -Os -w $f_bsm -DPEAR_WITH_$part -c "$HERE/compat/bsm_apple.c" -o "$WORK/obj/libbsm/pear_$part.o" || die "bsm_apple $part"
	done
	cc_all "$WORK/obj/libbsm" "$f_bsm" "$HERE/compat/bsm_apple.c"
	link libbsm.0 "$WORK/obj/libbsm" 1.0.0 1.0.0
	alias_lib libbsm.0 libbsm
	licence openbsm "$ob/LICENSE"
}

b_libpam() {
	apple_src OpenPAM OpenPAM-35 4109ed3e83de0ff27e0e5b8a2be9cf911ffda483
	ob=$S/openpam
	xnu_file bsd/sys/codesign.h "$WORK/xnu/System/sys/codesign.h"
	xnu_header kern/cs_blobs.h
	S=$WORK/src/OpenPAM
	pbx "$WORK/obj/libpam" "-I$HERE/compat -I$WORK/xnu -I$WORK/xnu/System -DHAVE_CONFIG_H -DOPENPAM_MODULES_DIR=\"/usr/lib/pam/\" -I$ob -I$ob/include -I$ob/lib -I$ob/lib/libpam" "$S/openpam.xcodeproj" "Build Library"
	link libpam.2 "$WORK/obj/libpam" 3.0.0 3.0.0
	alias_lib libpam.2 libpam
	licence openpam "$ob/LICENSE"
}

# static_make SOURCE BUILDDIR TARGETDIR... : configure and make static libraries (linked here with force_load).
static_make() {
	as=$1; ab=$2; shift 2
	rm -rf "$ab"; mkdir -p "$ab"
	(cd "$ab" && "$as/configure" CC="$CC" CXX="$CXX" CFLAGS="$BASEFLAGS -Os -w" CXXFLAGS="$BASEFLAGS -Os -w ${CXXSTD:-}" $CONF > configure.log 2>&1) || die "configure failed: $ab/configure.log"
	for d in "$@"; do make -C "$ab/$d" -j"$JOBS" > "$ab/make-$(basename "$d").log" 2>&1 || { grep -m5 error "$ab/make-$(basename "$d").log" >&2; die "make failed: $ab $d"; }; done
}

# LibreSSL 3.3.6, the version Apple's curl reports ("LibreSSL/3.3.6"): libcrypto.46, libssl.48.
b_libressl() {
	tar_src libressl https://ftp.openbsd.org/pub/OpenBSD/LibreSSL/libressl-3.3.6.tar.gz \
		3f28849365e1190db2baf9014ff9686012c25b1ca6df8b3a085f789e24fe4b9a
	ab=$WORK/obj/libressl.build
	f=$S/crypto/evp/e_aes.c
	[ -f "$f.orig" ] || cp "$f" "$f.orig"
	python3 "$HERE/patch.py" e_aes.c "$f.orig" "$f" || die "libressl patch failed"
	CONF="--enable-static --disable-shared --disable-tests --disable-dependency-tracking --with-openssldir=/private/etc/ssl" static_make "$S" "$ab" crypto ssl
	mkdir -p "$WORK/obj/crypto" "$WORK/obj/ssl"
	cp "$ab/crypto/.libs/libcrypto.a" "$WORK/obj/crypto/"; cp "$ab/ssl/.libs/libssl.a" "$WORK/obj/ssl/"
	cc_all "$WORK/obj/crypto" "-I$ab/include -I$S/include" "$HERE/compat/sha_legacy.c"
	link libcrypto.46 "$WORK/obj/crypto" 47.2.0 47.0.0
	link libssl.48 "$WORK/obj/ssl" 49.2.0 49.0.0 "$DST/usr/lib/libcrypto.46.dylib"
	licence libressl "$S/COPYING"
}

# MeCab: upstream taku910/mecab (BSD among its three licences).
b_mecab() {
	git_src mecab master 61b90ba6e669dc2d7d533d4a80d206f3b31d52b1 https://github.com/taku910/mecab.git
	od=$WORK/obj/mecab; rm -rf "$od"
	fl0="-std=gnu++11 -DDIC_VERSION=102 -DVERSION=\"0.996\" -DPACKAGE=\"mecab\" -DMECAB_DEFAULT_RC=\"/usr/local/etc/mecabrc\""
	for d in HAVE_ICONV HAVE_DIRENT_H HAVE_FCNTL_H HAVE_STDINT_H HAVE_SYS_MMAN_H HAVE_SYS_STAT_H HAVE_SYS_TYPES_H HAVE_UNISTD_H \
		HAVE_MMAP HAVE_OPENDIR HAVE_GETENV HAVE_PTHREAD_H HAVE_OSX_ATOMIC_OPS MECAB_USE_THREAD ICONV_CONST=; do
		case $d in *=) fl0="$fl0 -D$d" ;; *) fl0="$fl0 -D$d=1" ;; esac
	done
	for f in "$S"/mecab/src/*.cpp; do
		case $(basename "$f") in mecab-*.cpp|test_*.cpp|make_*.cpp) continue ;; esac
		cc_all "$od" "$fl0 -I$S/mecab/src" "$f"
	done
	link libmecab "$od" 1019.0.0 1.0.0 -liconv -lc++
	licence mecab "$S/mecab/BSD"
}

# libcoretls and libcoretls_cfhelpers: Apple's coreTLS.  corecrypto's headers are private:
# compat/coretls/corecrypto holds our own, over what libcorecrypto exports.
coretls_src() {
	apple_src coretls coreTLS-167 0e31699de32c98122ded49d0fd2f2cd37b704324
	for n in sslCrypto.c tls_handshake_priv.h; do
		f=$S/lib/$n
		[ -f "$f.orig" ] || cp "$f" "$f.orig"
		python3 "$HERE/patch.py" "$n" "$f.orig" "$f" || die "coretls patch failed"
	done
	fl0="-D__ASSERT_MACROS_DEFINE_VERSIONS_WITHOUT_UNDERSCORES=1 -include Security/SecCertificatePriv.h -include Security/SecECKey.h -include Security/SecRSAKey.h -include sys/stat.h -I$HERE/compat/coretls -I$HERE/compat -I$S/coretls_cfhelpers -I$S/lib -I$S/lib/headers"
	# Apple publishes tls_metrics.c and .h empty: the two calls are left out
	fl0="$fl0 -Dtls_metric_destroyed(x)=((void)(x)) -Dtls_metric_client_finished(x)=((void)(x))"
}

b_coretls() {
	coretls_src
	od=$WORK/obj/coretls; rm -rf "$od"; mkdir -p "$od"
	# the target links these static libraries of the same project
	for t in coretls coretls_ciphersuites coretls_handshake coretls_record coretls_stream_parser; do
		pbx "$od" "$fl0 -fblocks" "$S/coretls.xcodeproj" $t
	done
	printf 'const unsigned char coretlsVersionString[] = "@(#)PROGRAM:coretls  PROJECT:coreTLS-167\\n";\nconst double coretlsVersionNumber = 167.;\n' > "$od/version.c"
	cc_all "$od" "$fl0 -fblocks" "$HERE/compat/coretls_apple.c"
	cc_all "$od" "" "$od/version.c"
	link libcoretls "$od" 1.0.0 1.0.0
	licence coretls "$S/lib/sslMemory.c"
}

b_coretls_cfhelpers() {
	coretls_src
	b_need libcoretls
	od=$WORK/obj/cfhelpers; rm -rf "$od"; mkdir -p "$od"
	cc_all "$od" "$fl0" "$S"/coretls_cfhelpers/*.c "$S/lib/sslMemory.c"
	printf 'const unsigned char coretls_cfhelpersVersionString[] = "@(#)PROGRAM:coretls_cfhelpers  PROJECT:coreTLS-167\\n";\nconst double coretls_cfhelpersVersionNumber = 167.;\n' > "$od/version.c"
	cc_all "$od" "" "$od/version.c"
	link libcoretls_cfhelpers "$od" 1.0.0 1.0.0 -framework Security -framework CoreFoundation "$DST/usr/lib/libcoretls.dylib"
	licence coretls "$S/coretls_cfhelpers/tls_helpers.c"
}

# libcups: Apple's cups project.
b_cups() {
	apple_src cups cups-522.4 1ad81db3e0d8d58e4059316b7901622c186f4970
	b_need libz.1
	ab=$WORK/obj/cups.build
	rm -rf "$ab"; cp -R "$S/cups" "$ab"
	(cd "$ab" && ./configure CC="$CC" CXX="$CXX" CFLAGS="$BASEFLAGS -Os -w -I$HERE/compat -I$HERE/compat/cups" --enable-static --disable-shared > configure.log 2>&1 &&
		make -C cups -j"$JOBS" libcups.a > make.log 2>&1) || { grep -m5 error "$ab/make.log" >&2; die "cups build failed: $ab"; }
	mkdir -p "$WORK/obj/cups"; cp "$ab/cups/libcups.a" "$WORK/obj/cups/"
	cc_all "$WORK/obj/cups" "-I$ab" "$HERE/compat/cups_apple.c"
	link libcups.2 "$WORK/obj/cups" 2.14.0 2.0.0 "$DST/usr/lib/libz.1.dylib" -lresolv -liconv -framework CoreFoundation -framework Security -framework SystemConfiguration -framework Kerberos -framework GSS
	alias_lib libcups.2 libcups
	licence cups "$S/cups/LICENSE"
}

# libcurl: Apple's curl 8.7.1 with its configuration (config_mac): LibreSSL, SecureTransport, nghttp2, LDAP, GSS.
b_curl() {
	apple_src curl curl-166.0.0.0.1 5bd44caa14c16b8fcc2274537b0f51884b23af36
	b_need libcrypto.46; b_need libz.1; b_need libapple_nghttp2
	ssl=$WORK/src/libressl; inc=$WORK/obj/curl.inc
	rm -rf "$inc"; mkdir -p "$inc/nghttp2"
	cp -R "$ssl/include/openssl" "$inc/openssl"; cp "$WORK"/obj/libressl.build/include/openssl/*.h "$inc/openssl/" 2>/dev/null
	cp "$WORK"/src/nghttp2/lib/includes/nghttp2/nghttp2.h "$WORK"/obj/nghttp2.build/lib/includes/nghttp2/nghttp2ver.h "$inc/nghttp2/"
	pbx "$WORK/obj/curl" "-DHAVE_CONFIG_H -DBUILDING_LIBCURL -DOS=\"x86_64-apple-darwin25.0\" -I$S/config_mac -I$inc -I$S/curl/include -I$S/curl/lib" "$S/curl.xcodeproj" libcurl
	link libcurl.4 "$WORK/obj/curl" 9.0.0 7.0.0 "$DST/usr/lib/libcrypto.46.dylib" "$DST/usr/lib/libssl.48.dylib" "$DST/usr/lib/libapple_nghttp2.dylib" \
		"$DST/usr/lib/libz.1.dylib" -framework Security -framework CoreFoundation -framework SystemConfiguration -framework LDAP -framework Kerberos -framework GSS
	alias_lib libcurl.4 libcurl
	licence curl "$S/curl/COPYING"
}

# md.h: Apple's libmd project is the FreeBSD *hl.c wrappers over CommonCrypto, generated
# from one template, plus SHA-0.
b_libmd() {
	apple_src libmd libmd-7 284a3c2082134e5edf694197e07c6c74f7e45768
	gen=$WORK/obj/libmd.gen; mkdir -p "$gen"
	SRCROOT=$S BUILT_PRODUCTS_DIR=$gen sh "$S/xcodescripts/generate_sources.sh" || die "libmd: generate_sources"
	cc_all "$WORK/obj/libmd" "-I$HERE/compat -I$S/libmd -I$S/include" "$gen"/*hl.c "$S/libmd/sha0c.c"
	link libmd "$WORK/obj/libmd" 1.0.0 1.0.0
	licence libmd "$S/libmd.txt"
}

# Apple publishes no libxo project: Juniper's libxo (FreeBSD's contrib/libxo is the same release).
b_libxo() {
	git_src libxo 1.6.0 eb95553147d020b8e1bd04797e757cb1fc8f787f https://github.com/Juniper/libxo.git
	cc_all "$WORK/obj/libxo" "-I$HERE/compat/xo -I$S -I$S/libxo" \
		"$S/libxo/libxo.c" "$S/libxo/xo_encoder.c" "$S/libxo/xo_syslog.c" "$HERE/compat/xo_apple.c"
	link libxo "$WORK/obj/libxo" 1.0.0 1.0.0
	licence libxo "$S/Copyright"
}

# Apple publishes no libsbuf project: FreeBSD's userland sbuf(9) under macOS's usbuf names.
b_libsbuf() {
	S=$WORK/src/libsbuf; mkdir -p "$S/sys"
	fbsd=https://raw.githubusercontent.com/freebsd/freebsd-src/release/14.0.0
	sha_file "$S/subr_sbuf.c" "$fbsd/sys/kern/subr_sbuf.c" fb021c5f3db0b98cce5e66f18c360187b948a6856dc3e496fe5ee831714951c7
	sha_file "$S/subr_prf.c" "$fbsd/sys/kern/subr_prf.c" b5ce72b4fb39458b83fda827633d285f4a86304dde6b95e139cc99cad26d7516
	sha_file "$S/sys/sbuf.h" "$fbsd/sys/sys/sbuf.h" 082c21f6423f5f5bb5ea11d68a2062a6f0730cabe8d92d8e16d238268e871741
	cc_all "$WORK/obj/libsbuf" "-I$HERE/compat/sbuf -I$S -include $HERE/compat/usbuf_names.h" "$S/subr_sbuf.c" "$S/subr_prf.c"
	link libsbuf "$WORK/obj/libsbuf" 1.0.0 1.0.0
	sed -n '1,/\*\//p' "$S/subr_sbuf.c" > "$S/LICENSE"
	licence libsbuf "$S/LICENSE"
}

b_libipsec() {
	apple_src ipsec ipsec-1125 40d0e7aa01326d93716d58f4545795d270115779
	L=$S/ipsec-tools/libipsec; gen=$WORK/obj/ipsec.gen; mkdir -p "$gen"
	xcrun bison -y -p __libipsec -d -o "$gen/y.tab.c" "$L/policy_parse.y" || die "bison"
	cp "$gen/y.tab.h" "$gen/y_tab.h" 2>/dev/null
	xcrun flex -P__libipsec -o"$gen/policy_token.c" "$L/policy_token.l" || die "flex"
	cc_all "$WORK/obj/libipsec" "-D__APPLE_API_PRIVATE -DHAVE_CONFIG_H -DIPSEC_DEBUG -DINET6 -I$gen -I$L -I$S/ipsec-tools/Common -I$S/ipsec-tools/racoon" \
		"$L/ipsec_dump_policy.c" "$L/ipsec_get_policylen.c" "$L/ipsec_strerror.c" "$gen/y.tab.c" "$gen/policy_token.c"
	link libipsec.A "$WORK/obj/libipsec" 300.0.0 1.0.0
	alias_lib libipsec.A libipsec
	sed -n '1,/\*\//p' "$L/ipsec_strerror.c" > "$gen/LICENSE"
	licence libipsec "$gen/LICENSE"
}

# libiconv.2, libcharset.1 and libresolv.9: the build scripts of pearOS-bsd/libsystem, not a copy of them.
# (fetched by commit: main moves on, the revision built stays the one tested)
libsystem_src() {
	S=$WORK/src/libsystem
	[ "$(git -C "$S" rev-parse HEAD 2>/dev/null)" = "$LIBSYSTEM_COMMIT" ] && return 0
	rm -rf "$S"; git init -q "$S" && git -C "$S" fetch -q --depth 1 https://github.com/pearOS-bsd/libsystem.git "$LIBSYSTEM_COMMIT" &&
		git -C "$S" -c advice.detachedHead=false checkout -q FETCH_HEAD || die "fetch of libsystem failed"
}
b_libiconv() {
	libsystem_src
	CC="$CC $BASEFLAGS" sh "$S/src/libiconv/build.sh" "$WORK/obj/libiconv" || die "libiconv"
	cp -R "$WORK"/obj/libiconv/usr/lib/*.dylib "$WORK/obj/libiconv/usr/lib/i18n" "$DST/usr/lib/"
	alias_lib libiconv.2 libiconv
	alias_lib libcharset.1 libcharset
	licence libiconv "$S/upstream/libiconv/citrus/iconv.c"
}
b_libresolv() {
	libsystem_src
	CC="$CC $BASEFLAGS" sh "$S/src/libresolv/build.sh" "$WORK/obj/libresolv" || die "libresolv"
	cp "$WORK/obj/libresolv/usr/lib/libresolv.9.dylib" "$DST/usr/lib/"
	alias_lib libresolv.9 libresolv
	licence libresolv "$S/upstream/libresolv/res_init.c"
}

# b_need NAME: a library this one links with must exist.
b_need() { [ -f "$DST/usr/lib/$1.dylib" ] || die "build $1 first"; }

ALL="zlib bzip2 expat xz sqlite libffi ncurses libedit libxml2 libxslt libarchive xar libpcap libutil pcre nghttp2 cmark libbsm libpam libressl mecab cups curl coretls coretls_cfhelpers libmd libxo libsbuf libipsec libiconv libresolv"
LIBSYSTEM_COMMIT=60d835eaf9c13f83a8b901648898fc1eeb635275
failed=""
for t in ${*:-$ALL}; do
	echo "=== $t"
	( "b_$t" ) || failed="$failed $t"
done
cat "$WORK"/report/*.summary 2>/dev/null
[ -z "$failed" ] || { echo "FAILED:$failed"; exit 1; }
