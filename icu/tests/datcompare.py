#!/usr/bin/env python3
# BSD-2-Clause.  Compare two ICU data packages (icudt*.dat, little-endian "CmnD") item by item, by name, size and SHA-1 of the bytes.
#   datcompare.py APPLE.dat OURS.dat [expected-different-item ...]
# Exit 0 when every item exists on both sides and the only items that differ are the expected ones.
# Expected on macOS 26.7.2 (see README): the four time zone items (Apple's file has tz 2025b, ours 2026f; the system uses the
# newer rules from /var/db/timezone) and brkitr/thaidict.dict (one word more in Apple's: U+0E43 U+0E14 U+0E46).
import hashlib
import struct
import sys

EXPECTED = ["metaZones.res", "timezoneTypes.res", "windowsZones.res", "zoneinfo64.res", "brkitr/thaidict.dict"]


def items(path):
    b = open(path, "rb").read()
    hs = struct.unpack_from("<H", b, 0)[0]
    if b[2:4] != b"\xda\x27" or b[12:16] != b"CmnD":
        raise SystemExit("%s: not a little-endian ICU common data file" % path)
    n = struct.unpack_from("<I", b, hs)[0]
    ents = [struct.unpack_from("<II", b, hs + 4 + 8 * i) for i in range(n)]
    out = {}
    for i, (no, do) in enumerate(ents):
        name = b[hs + no:b.index(b"\0", hs + no)].decode()
        end = hs + ents[i + 1][1] if i + 1 < n else len(b)
        data = b[hs + do:end]
        out[name.split("/", 1)[1] if "/" in name else name] = (len(data), hashlib.sha1(data).hexdigest())
    return out


def main(a):
    if len(a) < 2:
        raise SystemExit(__doc__)
    apple, ours = items(a[0]), items(a[1])
    expected = set(a[2:]) if len(a) > 2 else set(EXPECTED)
    only_a, only_o = sorted(set(apple) - set(ours)), sorted(set(ours) - set(apple))
    differ = sorted(n for n in apple if n in ours and apple[n] != ours[n])
    print("items: apple %d, ours %d, only in apple %d, only in ours %d, differ %d" % (len(apple), len(ours), len(only_a), len(only_o), len(differ)))
    for n in differ:
        print("differs %s (%d bytes apple, %d ours)%s" % (n, apple[n][0], ours[n][0], "" if n in expected else "  UNEXPECTED"))
    for n in only_a:
        print("only in apple:", n)
    for n in only_o:
        print("only in ours:", n)
    return 1 if only_a or only_o or set(differ) - expected else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
