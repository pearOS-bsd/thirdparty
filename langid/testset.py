#!/usr/bin/env python3
"""Make the test strings: only text the training never sees.  SPDX-License-Identifier: BSD-2-Clause

usage: testset.py <work dir> <out.tsv> [test|dev]

Columns: language, source (held = held out Tatoeba and Common Voice sentences; udhr = Universal Declaration of Human
Rights, not a training source), length class, string.  The file is made when needed and is not stored in the repository.
"""

import os
import random
import re
import sys
import unicodedata
import xml.etree.ElementTree as ElementTree

import corpora
from invfile import LANGUAGES

UDHR_COMMIT = "e6a1b6f8cb048fba115d6b81bab47875a4eca0d8"
UDHR = "https://raw.githubusercontent.com/eric-muller/udhr/" + UDHR_COMMIT + "/data/udhr/udhr_%s.xml"
UDHR_CODES = dict(zip(LANGUAGES, ("eng deu_1996 fra nld ita spa dan fin nob pol por_PT swe hrv ces hun isl ron_2006 slk tur vie jpn "
                                  "cmn_hans cmn_hant yue kor rus ukr bul arb urd pes_1 heb ell_monotonic tha hin mar").split()))
CLASSES = (("word", 1), ("short", 3), ("sentence", 12), ("long", 60))       # size in words
NO_SPACES = {"ja", "zh-Hans", "zh-Hant", "yue-Hant", "th"}


def cut(sentences, lang, words, rng):
    """One string of about `words` words (2.5 characters count as a word where words are not separated)."""
    if words >= 60:
        picked = []
        while sum(map(len, picked)) < 250:
            picked.append(rng.choice(sentences))
        return " ".join(picked)
    s = rng.choice(sentences)
    if words >= 12:
        return s
    if lang in NO_SPACES:
        n = int(words * 2.5)
        start = rng.randrange(max(len(s) - n, 0) + 1)
        return s[start:start + n]
    tokens = [t for t in (re.sub(r"^\W+|\W+$", "", t) for t in s.split()) if t and not t.isdigit()]
    if not tokens:
        return ""
    start = rng.randrange(max(len(tokens) - words, 0) + 1)
    return " ".join(tokens[start:start + words])


def udhr(work, lang):
    path = os.path.join(work, "udhr", UDHR_CODES[lang] + ".xml")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    try:
        corpora.fetch(UDHR % UDHR_CODES[lang], path)
    except OSError:
        return []
    paragraphs = ElementTree.parse(path).getroot().iter("{http://efele.net/udhr}para")
    lines = [" ".join("".join(p.itertext()).split()) for p in paragraphs]
    return [line for line in lines if len(line) > 3]


def main(work, out, which="test"):
    rng = random.Random(7 + (which == "dev"))
    data, _ = corpora.load(work)
    wanted = 0 if which == "test" else 1
    with open(out, "w", encoding="utf-8") as f:
        for lang in LANGUAGES:
            held = [s for side in data[lang] for s in side if s and len(s) < 400 and corpora.part(s) == wanted]
            sources = [("held", held, 50)]
            if which == "test":
                sources.append(("udhr", udhr(work, lang), 25))
            for name, sentences, count in sources:
                if not sentences:
                    print("no %s text for %s" % (name, lang), file=sys.stderr)
                    continue
                for label, words in CLASSES:
                    made = tries = 0
                    while made < count and tries < count * 20:
                        tries += 1
                        s = cut(sentences, lang, words, rng)
                        s = unicodedata.normalize("NFC", " ".join(s.split()))[:400]
                        if len(s) >= 2 and any(c.isalpha() for c in s):
                            f.write("%s\t%s\t%s\t%s\n" % (lang, name, label, s))
                            made += 1


if __name__ == "__main__":
    main(*sys.argv[1:])
