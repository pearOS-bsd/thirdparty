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

xcrun clang -fobjc-arc -arch "$ARCH" -mmacosx-version-min="${MINOS:-26.0}" \
	-framework Foundation -o "$R/foundationdiff" "$HERE/foundationdiff.m"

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

# the same for Apple's Foundation
"$R/foundationdiff" > "$R/f-apple.txt" 2> "$R/f-apple.err"
DYLD_LIBRARY_PATH="$LIB" "$R/foundationdiff" > "$R/f-ours.txt" 2> "$R/f-ours.err"
cat "$R/f-ours.err"
grep -q "libicucore: $LIB/" "$R/f-ours.err" || { echo "FAIL: Foundation did not get our library" >&2; exit 1; }
if grep -q "libicucore: /usr/lib/" "$R/f-ours.err"; then echo "FAIL: two libicucore loaded" >&2; exit 1; fi

status=0
for run in ours ours-data f-ours; do
	case $run in f-*) ref=$R/f-apple.txt ;; *) ref=$R/apple.txt ;; esac
	n=$(diff "$ref" "$R/$run.txt" | grep -c '^>' || true)
	echo "$run: $n of $(wc -l < "$ref" | tr -d ' ') lines differ"
	diff "$ref" "$R/$run.txt" > "$R/$run.diff" || status=1
done

# 3. identity of the dylib and the contents of the data file
for f in /usr/lib/libicucore.A.dylib "$LIB/libicucore.A.dylib"; do
	xcrun dyld_info -platform -linked_dylibs "$f" 2>/dev/null | tail -n +2 > "$R/id.$([ "$f" = "$LIB/libicucore.A.dylib" ] && echo ours || echo apple)" || true
done
diff "$R/id.apple" "$R/id.ours" > "$R/id.diff" || cat "$R/id.diff"
ICUPKG=$WORK/obj/bin/icupkg
if [ -x "$ICUPKG" ] && [ -f /usr/share/icu/icudt78l.dat ]; then
	for side in apple ours; do
		d=/usr/share/icu/icudt78l.dat
		[ $side = ours ] && d=$WORK/dst/usr/share/icu/icudt78l.dat
		DYLD_LIBRARY_PATH="$WORK/obj/lib:$WORK/obj/stubdata" "$ICUPKG" -l "$d" | sort > "$R/data.$side"
		echo "data $side: $(wc -l < "$R/data.$side" | tr -d ' ') items, $(wc -c < "$d" | tr -d ' ') bytes"
	done
	comm -23 "$R/data.apple" "$R/data.ours" > "$R/data.missing"
	echo "data items of Apple's file not in ours: $(wc -l < "$R/data.missing" | tr -d ' ')"
fi
# the data file item by item (names, sizes, bytes): only the time zone items and one Thai dictionary word may differ (tests/datcompare.py)
if [ -f /usr/share/icu/icudt78l.dat ]; then
	python3 "$HERE/datcompare.py" /usr/share/icu/icudt78l.dat "$WORK/dst/usr/share/icu/icudt78l.dat" | tee "$R/data.compare" || status=1
	cmp "$WORK/dst/usr/share/icu/icutzformat.txt" /usr/share/icu/icutzformat.txt || { echo "FAIL: icutzformat.txt differs from Apple's"; status=1; }
fi
[ -s "$R/exports.missing" ] && status=1
exit $status
