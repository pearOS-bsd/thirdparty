# Shared helpers of cache-libs (sourced by build.sh).  Runs on macOS with the command line tools.

SDK=$(xcrun --sdk macosx --show-sdk-path)
CC=$(xcrun --sdk macosx --find clang)
CXX=$(xcrun --sdk macosx --find clang++)
NM=$(xcrun --sdk macosx --find nm)
ARCH=${ARCH:-x86_64}
MINOS=${MINOS:-26.0}
JOBS=${JOBS:-$(sysctl -n hw.ncpu)}
BASEFLAGS="-arch $ARCH -mmacosx-version-min=$MINOS -isysroot $SDK"

# apple_src NAME TAG COMMIT: a pinned release of apple-oss-distributions in $WORK/src/NAME.
apple_src() {
	git_src "$1" "$2" "$3" "https://github.com/apple-oss-distributions/$1.git"
}

# git_src NAME TAG COMMIT URL
git_src() {
	S=$WORK/src/$1
	if [ ! -d "$S/.git" ]; then
		rm -rf "$S.tmp"
		git -c advice.detachedHead=false clone -q --depth 1 --branch "$2" "$4" "$S.tmp" || die "clone of $1 failed"
		mv "$S.tmp" "$S"
	fi
	got=$(git -C "$S" rev-parse HEAD)
	[ "$got" = "$3" ] || die "$1: wrong source revision $got (wanted $3)"
}

# tar_src NAME URL SHA256: a release tarball unpacked in $WORK/src/NAME.
tar_src() {
	S=$WORK/src/$1
	[ -d "$S" ] && return 0
	f=$WORK/src/$1.tar
	curl -fsSL --retry 3 --connect-timeout 30 --max-time 600 --speed-limit 1000 --speed-time 60 -o "$f" "$2" || die "download of $1 failed"
	got=$(shasum -a 256 "$f" | cut -d' ' -f1)
	[ "$got" = "$3" ] || die "$1: wrong checksum $got"
	mkdir -p "$S.tmp" && tar -C "$S.tmp" --strip-components 1 -xf "$f" && mv "$S.tmp" "$S"
}

# sha_file DEST URL SHA256: one pinned source file.
sha_file() {
	[ -s "$1" ] || curl -fsSL --retry 3 --connect-timeout 30 --max-time 600 --speed-limit 1000 --speed-time 60 -o "$1" "$2" || die "download failed: $2"
	got=$(shasum -a 256 "$1" | cut -d' ' -f1)
	[ "$got" = "$3" ] || die "$1: wrong checksum $got"
}

XNU_TAG=xnu-12377.121.6

# xnu_file PATH DEST: one header of Apple's xnu that the SDK does not ship.
xnu_file() {
	[ -s "$2" ] && return 0
	mkdir -p "$(dirname "$2")"
	curl -fsSL --retry 3 --connect-timeout 30 --max-time 600 --speed-limit 1000 --speed-time 60 -o "$2" "https://raw.githubusercontent.com/apple-oss-distributions/xnu/$XNU_TAG/$1" || die "no xnu file $1"
}

# xnu_header PATH (of osfmk) and bsd_header PATH (of bsd).
xnu_header() { xnu_file "osfmk/$1" "$WORK/xnu/System/$1"; }
bsd_header() { xnu_file "bsd/$1" "$WORK/xnu/bsd/$1"; }

die() { echo "cache-libs: $*" >&2; exit 1; }

# cc_all OBJDIR "FLAGS" FILE...: compile each file into OBJDIR.
cc_all() {
	od=$1; fl=$2; shift 2
	mkdir -p "$od"
	for f in "$@"; do
		o=$od/$(basename "${f%.*}").o
		case $f in
		*.cpp|*.cc) "$CXX" $BASEFLAGS -Os -w $fl -c "$f" -o "$o" || die "compile failed: $f" ;;
		*) "$CC" $BASEFLAGS -Os -w $fl -c "$f" -o "$o" || die "compile failed: $f" ;;
		esac
	done
}

# link NAME OBJDIR CURRENT COMPAT [link flags...]
# NAME is the file name in /usr/lib without ".dylib".  Exports exactly the names of
# Apple's library (exports/NAME.exp); names that nothing defines are listed in
# $WORK/report/NAME.missing.
link() {
	name=$1; od=$2; cur=$3; compat=$4; shift 4
	mkdir -p "$DST/usr/lib" "$WORK/report"
	objs=""; arch_objs=""
	for o_ in "$od"/*.o "$od"/*.a; do
		case $o_ in
		*"*"*) ;;
		*.a) objs="$objs -Wl,-force_load,$o_"; arch_objs="$arch_objs $o_" ;;
		*) objs="$objs $o_"; arch_objs="$arch_objs $o_" ;;
		esac
	done
	"$NM" -g -U -j $arch_objs | grep -v ':$' | grep . | LC_ALL=C sort -u > "$WORK/report/$name.defined"
	LC_ALL=C sort -u "$HERE/exports/$name.exp" > "$WORK/report/$name.apple"
	LC_ALL=C comm -12 "$WORK/report/$name.defined" "$WORK/report/$name.apple" > "$WORK/report/$name.export"
	LC_ALL=C comm -13 "$WORK/report/$name.defined" "$WORK/report/$name.apple" > "$WORK/report/$name.missing"
	v=""
	[ -n "$cur" ] && v="-current_version $cur"
	[ -n "$compat" ] && v="$v -compatibility_version $compat"
	"$CC" $BASEFLAGS -dynamiclib -dead_strip $v -install_name "/usr/lib/$name.dylib" \
		-Wl,-exported_symbols_list,"$WORK/report/$name.export" \
		-o "$DST/usr/lib/$name.dylib" $objs "$@" || die "link failed: $name"
	codesign -f -s - "$DST/usr/lib/$name.dylib" 2>/dev/null
	printf '%s exports %s of %s\n' "$name" "$(wc -l < "$WORK/report/$name.export" | tr -d ' ')" \
		"$(wc -l < "$WORK/report/$name.apple" | tr -d ' ')" | tee "$WORK/report/$name.summary"
}

# alias_lib REAL ALIAS: the short name Apple also ships as a link.
alias_lib() { ln -sf "$1.dylib" "$DST/usr/lib/$2.dylib"; }
