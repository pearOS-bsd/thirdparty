# libicucore.A.dylib

Apple's ICU (ICU 78.1, Unicode 17.0), the library macOS ships as
`/usr/lib/libicucore.A.dylib`, built from the published source, with its data
file `/usr/share/icu/icudt78l.dat`.

    sh icu/build.sh work          # on macOS, command line tools
    sh icu/tests/run.sh work      # compare with the running macOS

Use it for one program on a Mac or on pearOS:

    DYLD_LIBRARY_PATH=$PWD/work/dst/usr/lib ICU_DATA=$PWD/work/dst/usr/share/icu program

## Measured (CI, macOS 26 runner, x86_64)

| check | result |
|---|---|
| exported symbols | 8996 of 8996, none extra |
| `tests/icudiff.cpp`, our code with Apple's data and with our data | 0 of 8385 lines differ |
| `tests/foundationdiff.m` (Apple's Foundation bound to our library) | 0 of 138 lines differ |
| items in the data file | 4992 of 4992 names (contents not compared item by item) |
| on pearOS (FreeBSD 14.5 + darwinator + dyld), `icudiff` | 0 of 8385 lines differ from Apple's library in the same system |

## On the Mac VM (macOS 26.7.2, SIP off, 2026-12-15)

The test programs give the same lines as with Apple's library.  Finder, Dock,
SystemUIServer, Spotlight, TextEdit, System Settings, Calendar and Calculator
ran with our library loaded instead of Apple's (checked with `lsof`), without a
new crash report, and a screenshot showed nothing different.  This was done for
the running session only:

    launchctl debug gui/$UID/com.apple.Finder --environment DYLD_LIBRARY_PATH=<dir>
    launchctl kickstart -k gui/$UID/com.apple.Finder      # as root
    open --env DYLD_LIBRARY_PATH=<dir> -a Calendar

It needs `amfi_get_out_of_my_way=1`.  `launchctl setenv` alone did not reach
the desktop programs.

Do not set `ICU_DATA` for sandboxed programs: the sandbox denies a data file
outside `/usr/share/icu`, and Calendar and Calculator then crash, with Apple's
library too.  They ran with our code and the data file of the system.  Our data
file ran under Finder, Dock and the other programs that are not sandboxed.

## Known differences

* Built with the public SDK, so `LC_BUILD_VERSION` names that SDK.
* Signed ad hoc, not by Apple.
* x86_64 only.  Apple's file in the shared cache is x86_64h, and arm64e on
  Apple silicon.
* The data file is not byte identical to Apple's (35 444 512 bytes, Apple's file 35 444 880).  Item by item
  (`tests/datcompare.py`, 2026-12-23, macOS 26.7.2 build 25G332): 4992 of 4992 items exist on both sides and 4987
  are byte identical.  The five that differ:
  * `zoneinfo64.res`, `metaZones.res`, `timezoneTypes.res`, `windowsZones.res`: Apple's file holds tz 2025b, ours
    2026f.  A Mac uses 2026f too, from `/var/db/timezone/icutz/icutz44l.dat` (a system update asset), so the answers
    are the same as ours (checked below).
  * `brkitr/thaidict.dict`: same size, different bytes.  Read key by key with ICU's `BytesTrie::Iterator`, Apple's
    trie has 26 394 words and ours 26 393; the one missing in ours is U+0E43 U+0E14 U+0E46 (ใดๆ).  The tag
    `ICU-76142.5.1.200` is older than the data in macOS 26.7.2.  Not fixed: we do not edit upstream's word list.
* `icutzformat.txt` is the same 3 bytes (`44l`) as Apple's.  ICU reads it only when `/var/db/timezone/icutz` exists.

## Checked on the lab VM (FreeBSD + darwinator, Apple's libicucore from the shared cache), 2026-12-23

`ICU_DATA=<dir with our icudt78l.dat> icudiff` and Apple's other programs: the program opens our file (ktrace shows
`<dir>/icudt78l.dat`), and the 8385 lines of `tests/icudiff.cpp` are identical to the real Mac (macOS 26.7.2 VM):
0 of 8385 differ.  With Apple's own data file on the same VM one line differs: `tzdata 2025b` instead of `2026f`.
* The build needs a Mac (or a macOS runner).

`/usr/lib/libicucore.A.dylib` exists on macOS only inside the shared cache, so
it cannot be replaced on disk without changing the sealed system volume.  The
override above is the way to run it there.
