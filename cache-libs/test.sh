#!/bin/sh
# Differential tests: every program is built once against the SDK, run with Apple's
# library and again with ours (DYLD_LIBRARY_PATH).  Outputs must be equal and dyld must
# report that our file was loaded.
#
#   sh test.sh WORK [name...]     on macOS, after build.sh WORK
#
# The programs stay in WORK/test/bin and Apple's outputs in WORK/test/NAME.apple, so the
# same pair can be run on pearOS.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=$(cd "$1" && pwd)
shift
T=$WORK/test
mkdir -p "$T/bin" "$T/run"
SDK=$(xcrun --sdk macosx --show-sdk-path)
CC=$(xcrun --sdk macosx --find clang)

# name:library that must be loaded from our directory:link flags
LIST="zlib:libz.1:-lz
bzip2:libbz2.1.0:-lbz2
expat:libexpat.1:-lexpat
xz:liblzma.5:-llzma
sqlite:libsqlite3:-lsqlite3
libffi:libffi:-lffi
ncurses:libncurses.5.4:-lform -lmenu -lpanel -lncurses
libedit:libedit.3:-ledit
libxml2:libxml2.2:-I$SDK/usr/include/libxml2 -lxml2
libxslt:libxslt.1:-I$SDK/usr/include/libxml2 -lxslt -lexslt -lxml2
libarchive:libarchive.2:-larchive
xar:libxar.1:-lxar
libpcap:libpcap.A:-lpcap
libutil:libutil:-lutil
pcre:libpcre.0:-lpcreposix -lpcre
pcre2:libpcre2-8.0:-lpcre2-posix -lpcre2-8
nghttp2:libapple_nghttp2:-lapple_nghttp2
cmark:libcmark-gfm:-lcmark-gfm
libbsm:libbsm.0:-lbsm
libpam:libpam.2:-lpam
sqlite_private:libsqlite3:-fblocks -lsqlite3
libcrypto:libcrypto.46:
mecab:libmecab:
cups:libcups.2:-lcups
curl:libcurl.4:-lcurl
coretls:libcoretls_cfhelpers:
coretls_handshake:libcoretls:-I$WORK/src/coretls/lib -I$WORK/src/coretls/tls_test/test-certs -I$HERE/compat/coretls -framework Security -framework CoreFoundation
libmd:libmd:-lmd
libxo:libxo:-lxo
libsbuf:libsbuf:-lsbuf
libipsec:libipsec.A:-lipsec
libiconv:libiconv.2:-liconv
libresolv:libresolv.9:-lresolv"

status=0
printf '%s\n' "$LIST" > "$T/list"
while IFS=: read -r name lib flags; do
	if [ $# -gt 0 ]; then case " $* " in *" $name "*) ;; *) continue ;; esac; fi
	# shellcheck disable=SC2086
	if ! "$CC" -w -isysroot "$SDK" "$HERE/tests/$name.c" -o "$T/bin/$name" $flags 2> "$T/$name.cc"; then
		echo "$name BUILD-FAILED"; head -5 "$T/$name.cc"; status=1; continue
	fi
	(cd "$T/run" && "$T/bin/$name" > "$T/$name.apple" 2>&1); a=$?
	(cd "$T/run" && DYLD_LIBRARY_PATH="$WORK/dst/usr/lib" DYLD_PRINT_LIBRARIES=1 "$T/bin/$name" > "$T/$name.raw" 2>&1); o=$?
	grep '^dyld\[' "$T/$name.raw" > "$T/$name.loaded"
	grep -v '^dyld\[' "$T/$name.raw" > "$T/$name.ours"
	lines=$(wc -l < "$T/$name.apple" | tr -d ' ')
	if ! grep -q "$WORK/dst/usr/lib/$lib.dylib" "$T/$name.loaded"; then
		echo "$name NOT-LOADED ($lib, exit $o)"; status=1
	elif [ $a -ne 0 ] || [ $o -ne 0 ]; then
		echo "$name EXIT apple=$a ours=$o"; diff "$T/$name.apple" "$T/$name.ours" | head -10; status=1
	elif diff "$T/$name.apple" "$T/$name.ours" > "$T/$name.diff"; then
		echo "$name SAME ($lines lines)"
	else
		echo "$name DIFF ($(grep -c '^<' "$T/$name.diff") of $lines lines)"; status=1
	fi
done < "$T/list"
exit $status
