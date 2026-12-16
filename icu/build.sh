#!/bin/sh
# Build Apple's ICU as libicucore.A.dylib plus its data file (icudt78l.dat).
# Runs on macOS with the command line tools.
#
#   sh build.sh [workdir]           workdir defaults to ./build
#   ICU_SRC=/path sh build.sh ...   use an existing checkout of the pinned tag
#   ARCH=x86_64                     target architecture
#   MINOS=26.0                      deployment target (lower it on an older host)
#
# Output: <workdir>/dst/usr/lib/libicucore.A.dylib
#         <workdir>/dst/usr/share/icu/{icudt78l.dat,icutzformat.txt}
#         <workdir>/dst/usr/local/include/unicode/*.h  (needed by the tests)
#
# The compiler flags and the link line follow the top level makefile of the
# Apple release, which itself needs Apple's internal SDK.
set -eu

TAG=ICU-76142.5.1.200
COMMIT=b7321cfa96c67c5985d04e0ae7fa0f5a95e29ba7
# Time zone rules newer than the ones in the tree (Apple does the same from its
# SDK).  Unicode License V3.
TZ_VERSION=2026f
TZ_COMMIT=6eac2f4d349d9f4a0825103bb41845d8e5ab7add

HERE=$(cd "$(dirname "$0")" && pwd)
WORK=${1:-$HERE/build}
mkdir -p "$WORK"
WORK=$(cd "$WORK" && pwd)
ARCH=${ARCH:-x86_64}
MINOS=${MINOS:-26.0}
JOBS=${JOBS:-$(sysctl -n hw.ncpu)}

SRC=${ICU_SRC:-$WORK/src}
if [ ! -d "$SRC/icu/icu4c/source" ]; then
	git clone -q --depth 1 --branch "$TAG" https://github.com/apple-oss-distributions/ICU.git "$SRC"
fi
if [ -d "$SRC/.git" ]; then
	got=$(git -C "$SRC" rev-parse HEAD)
	[ "$got" = "$COMMIT" ] || { echo "wrong source revision: $got" >&2; exit 1; }
fi
S=$SRC/icu/icu4c/source
for f in zoneinfo64.txt metaZones.txt timezoneTypes.txt windowsZones.txt; do
	curl -fsSL --retry 3 -o "$S/data/misc/$f" \
		"https://raw.githubusercontent.com/unicode-org/icu-data/$TZ_COMMIT/tzdata/icunew/$TZ_VERSION/44/$f"
done

OUT=$WORK/obj
DST=$WORK/dst
SDK=$(xcrun --sdk macosx --show-sdk-path)
CC=$(xcrun --sdk macosx --find clang)
CXX=$(xcrun --sdk macosx --find clang++)
TARGET="-arch $ARCH -mmacosx-version-min=$MINOS"
# Apple's dylib is zippered (macOS and Mac Catalyst).
VARIANT="-target $ARCH-apple-macos$MINOS -target-variant $ARCH-apple-ios$MINOS-macabi"
DEFS="-DU_SHOW_CPLUSPLUS_API=1 -DU_SHOW_INTERNAL_API=1 -DU_TIMEZONE=timezone -DICU_DATA_DIR=\\\"/usr/share/icu\\\" -DU_TIMEZONE_FILES_DIR=\\\"/var/db/timezone/icutz\\\" -DU_TIMEZONE_PACKAGE=\\\"icutz44l\\\" -DUCONFIG_NO_MF2=1"
HARD="-D_FORTIFY_SOURCE=2 -fstack-protector-strong -ftrivial-auto-var-init=zero"
CFLAGS="-I$HERE/compat $DEFS $HARD $TARGET -isysroot $SDK -Os -fno-exceptions -fvisibility=hidden"
CXXFLAGS="--std=c++17 $CFLAGS -fvisibility-inlines-hidden"

mkdir -p "$OUT"
cd "$OUT"
if [ ! -f Makefile ]; then
	CC="$CC" CXX="$CXX" CPPFLAGS="-I$HERE/compat -DSTD_INSPIRED -isysroot $SDK -arch $ARCH" \
	CFLAGS="$CFLAGS" CXXFLAGS="$CXXFLAGS" \
		"$S/runConfigureICU" MacOSX --srcdir="$S" --disable-renaming --disable-extras \
		--disable-layout --disable-samples --disable-tests \
		--with-data-packaging=archive --prefix=/usr/local
	cp "$S/common/Makefile.local" common/
	cp "$S/i18n/Makefile.local" i18n/
fi
make -j"$JOBS" CC="$CC" CXX="$CXX" CFLAGS="$CFLAGS" CXXFLAGS="$CXXFLAGS"

mkdir -p "$DST/usr/lib" "$DST/usr/share/icu" "$DST/usr/local/include/unicode"
"$CXX" -dynamiclib -dynamic $VARIANT -isysroot "$SDK" -Os -fno-exceptions -dead_strip \
	-current_version 78.1 -compatibility_version 1 \
	-install_name /usr/lib/libicucore.A.dylib \
	-Wl,-unexported_symbols_list,"$S/common/common_weakexterns.unexports" \
	-Wl,-unexported_symbols_list,"$S/i18n/i18n_weakexterns.unexports" \
	-o "$DST/usr/lib/libicucore.A.dylib" \
	stubdata/*.o common/*.o i18n/*.o io/*.o
ln -sf libicucore.A.dylib "$DST/usr/lib/libicucore.dylib"
codesign -f -s - "$DST/usr/lib/libicucore.A.dylib"

cp data/out/icudt78l.dat "$DST/usr/share/icu/"
printf '44l' > "$DST/usr/share/icu/icutzformat.txt"
cp "$S"/common/unicode/*.h "$S"/i18n/unicode/*.h "$S"/io/unicode/*.h "$DST/usr/local/include/unicode/"
cp "$SRC/icu/LICENSE" "$DST/usr/share/icu/LICENSE.ICU"
mkdir -p "$DST/System/Library/FeatureFlags/Domain"
cp "$SRC/apple/featureFlags/ICU.plist" "$DST/System/Library/FeatureFlags/Domain/"

ls -l "$DST/usr/lib/libicucore.A.dylib" "$DST/usr/share/icu/icudt78l.dat"
