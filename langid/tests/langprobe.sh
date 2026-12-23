#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# Answers of Apple's reader for a file of ours, on a Mac (the reader honours APPLE_FRAMEWORKS_ROOT).
# usage: langprobe.sh <langid.inv or -> <strings.txt>      ("-": the Mac's own file)
set -e
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -f "$work/langprobe" "$work/root/usr/share/langid/langid.inv"; rmdir "$work/root/usr/share/langid" "$work/root/usr/share" "$work/root/usr" "$work/root" "$work" 2>/dev/null || true' EXIT
clang -fobjc-arc -framework Foundation -framework NaturalLanguage -o "$work/langprobe" "$here/langprobe.m"
if [ "$1" != - ]; then
	mkdir -p "$work/root/usr/share/langid"
	cp "$1" "$work/root/usr/share/langid/langid.inv"
	APPLE_FRAMEWORKS_ROOT="$work/root" "$work/langprobe" 3 < "$2"
else
	"$work/langprobe" 3 < "$2"
fi
