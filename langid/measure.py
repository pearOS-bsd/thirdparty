#!/usr/bin/env python3
"""Compare answers.  SPDX-License-Identifier: BSD-2-Clause

usage:
  measure.py strings <test.tsv>                      print the strings, for a program that reads lines
  measure.py model <file.inv> <test.tsv>             accuracy of the file, with our model of the reader
  measure.py compare <test.tsv> <mac.txt> <ours.txt> agreement of two runs of langprobe (tab separated answers, one line
                                                     per string: CFStringTokenizer, NSLinguisticTagger, ...)
"""

import collections
import sys

from invfile import Reader


def rows(path):
    with open(path, encoding="utf-8") as f:
        return [line.rstrip("\n").split("\t") for line in f]


def table(title, items):
    """items: (language, source, class, [flags])"""
    names = list(items[0][3]) if items else []
    print("\n%s (%d strings)" % (title, len(items)))
    for key, index in (("all", None), ("source", 1), ("length", 2), ("language", 0)):
        groups = collections.defaultdict(list)
        for item in items:
            groups["all" if index is None else item[index]].append(item[3])
        for group, flags in groups.items():
            print("  %-8s %-9s n=%-5d %s" % (key, group, len(flags),
                  "  ".join("%s %5.1f%%" % (n, 100.0 * sum(f[n] for f in flags) / len(flags)) for n in names)))


def main(argv):
    if argv[0] == "strings":
        for row in rows(argv[1]):
            print(row[3])
    elif argv[0] == "model":
        reader = Reader(argv[1])
        table("model of the reader, true labels", [(r[0], r[1], r[2], {"accuracy": reader.identify(r[3]) == r[0]}) for r in rows(argv[2])])
    elif argv[0] == "compare":
        test, mac, ours = rows(argv[1]), rows(argv[2]), rows(argv[3])
        assert len(test) == len(mac) == len(ours), (len(test), len(mac), len(ours))
        for column, api in enumerate(("CFStringTokenizerCopyBestStringLanguage", "NSLinguisticTagger dominantLanguage")):
            table(api, [(t[0], t[1], t[2], {"agreement": m[column] == o[column], "mac correct": m[column] == t[0],
                                            "ours correct": o[column] == t[0]}) for t, m, o in zip(test, mac, ours)])
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
