#!/bin/sh
# Compare our libicucore with the one of the running macOS.
#   sh tests/run.sh <workdir of build.sh> [report dir]
# Passes when: every export of Apple's dylib exists in ours, ours is really the
# loaded image, and the program prints the same lines (code with Apple's data,
# and code with our data).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=$(cd "$1" && pwd)
R=${2:-$WORK/report}
mkdir -p "$R"
R=$(cd "$R" && pwd)
LIB=$WORK/dst/usr/lib
ARCH=${ARCH:-x86_64}

xcrun clang++ -std=c++17 -arch "$ARCH" -mmacosx-version-min="${MINOS:-26.0}" \
	-DU_DISABLE_RENAMING=1 -DU_SHOW_CPLUSPLUS_API=0 -I"$WORK/dst/usr/local/include" \
	-o "$R/icudiff" "$HERE/icudiff.cpp" "$LIB/libicucore.A.dylib"

# 1. exports.  Apple's dylib lives in the shared cache only, so ask dyld_info.
xcrun dyld_info -arch "$ARCH" -exports /usr/lib/libicucore.A.dylib 2>/dev/null |
	awk '$1 ~ /^0x/ {print $2} $1 == "[re-export]" {print $2}' | sort -u > "$R/exports.apple" || true
if [ ! -s "$R/exports.apple" ]; then
	xcrun dyld_info -exports /usr/lib/libicucore.A.dylib | awk '$1 ~ /^0x/ {print $2}' | sort -u > "$R/exports.apple"
fi
nm -gUj -arch "$ARCH" "$LIB/libicucore.A.dylib" | sort -u > "$R/exports.ours"
comm -23 "$R/exports.apple" "$R/exports.ours" > "$R/exports.missing"
comm -13 "$R/exports.apple" "$R/exports.ours" > "$R/exports.extra"
echo "exports: apple $(wc -l < "$R/exports.apple"), ours $(wc -l < "$R/exports.ours")," \
	"missing $(wc -l < "$R/exports.missing"), extra $(wc -l < "$R/exports.extra")"

# 2. behaviour
"$R/icudiff" > "$R/apple.txt" 2> "$R/apple.err"
DYLD_LIBRARY_PATH="$LIB" "$R/icudiff" > "$R/ours.txt" 2> "$R/ours.err"
DYLD_LIBRARY_PATH="$LIB" ICU_DATA="$WORK/dst/usr/share/icu" "$R/icudiff" > "$R/ours-data.txt" 2> "$R/ours-data.err"
cat "$R/apple.err" "$R/ours.err" "$R/ours-data.err"
grep -q "libicucore: $LIB/" "$R/ours.err" || { echo "FAIL: the override did not load our library" >&2; exit 1; }
if grep -q "libicucore: $LIB/" "$R/apple.err"; then echo "FAIL: the reference run used our library" >&2; exit 1; fi

status=0
for run in ours ours-data; do
	n=$(diff "$R/apple.txt" "$R/$run.txt" | grep -c '^>' || true)
	echo "$run: $n of $(wc -l < "$R/apple.txt") lines differ"
	diff "$R/apple.txt" "$R/$run.txt" > "$R/$run.diff" || status=1
done
[ -s "$R/exports.missing" ] && status=1
exit $status
