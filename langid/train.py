#!/usr/bin/env python3
"""Train our language identification weights and write langid.inv.  SPDX-License-Identifier: BSD-2-Clause

usage: train.py <work dir> <out langid.inv>       (needs numpy; about 4 GB of memory, a few minutes)

The reader (liblangid) adds, for every n-gram of the text it finds in the file, one unsigned byte per language and
takes the largest sum: a linear classifier with non-negative integer weights.  The features are UTF-16 n-grams of
1 to 5 units, kept as they are written (no case folding, as the reader does none).  A weight is the logarithm of the
n-gram's relative frequency in our training text of that language, capped.  The floor and the cap were chosen on the
dev set (README.md); discriminative fitting was tried and left out (more accurate, less like a Mac).  Nothing comes from
Apple's file.
"""

import os
import random
import sys
import unicodedata

import numpy as np

import corpora
from invfile import LANGUAGES, write

NGRAM = 5
NLANG = len(LANGUAGES)
CHARS_PER_LANGUAGE = 1500000      # UTF-16 units of training text (less where a corpus is smaller)
GRAMS_PER_LANGUAGE = 14000        # most frequent n-grams of each language; the union is the key set
MIN_COUNT = 3
FLOOR = 1e-7                      # relative frequency that gets weight 0
SCALE = 16.0
CAP = 155                         # the largest weight


# The writing systems a language is written in.  An n-gram with letters of another one gets no weight for the language (our
# corpora hold quoted foreign words; without this a short English word could come out as Cantonese).
SCRIPTS = (("LATIN", "en de fr nl it es da fi nb pl pt sv hr cs hu is ro sk tr vi"),
           ("CYRILLIC", "ru uk bg"), ("ARABIC", "ar ur fa"), ("HEBREW", "he"), ("GREEK", "el"), ("THAI", "th"),
           ("DEVANAGARI", "hi mr"), ("HANGUL", "ko"), ("HIRAGANA KATAKANA", "ja"), ("CJK", "ja zh-Hans zh-Hant yue-Hant ko"))


def allowed_languages(gram, cache={}):
    """A vector of 0/1: the languages whose writing system covers every letter of the n-gram."""
    ok = np.ones(NLANG, dtype=np.float32)
    for c in gram:
        v = cache.get(c)
        if v is None:
            name = unicodedata.name(c, "").split(" ")[0]
            v = np.ones(NLANG, dtype=np.float32)
            if c.isalpha():
                users = [l for scripts, l in SCRIPTS if name in scripts.split()]
                if users:
                    v = np.array([float(lang in " ".join(users).split()) for lang in LANGUAGES], dtype=np.float32)
            cache[c] = v
        ok = ok * v
    return ok


def units(text):
    return np.frombuffer(text.encode("utf-16-le", "surrogatepass"), dtype="<u2")


def training_text(data, s2t, rng):
    """One array of UTF-16 units per language; sentences are separated by a 0."""
    out = []
    for lang in LANGUAGES:
        sets = [[s for s in side if s and corpora.part(s) >= 2] for side in data[lang]]
        if lang == "zh-Hant":
            sets.append([s.translate(s2t) for s in data["zh-Hans"][1] if s and corpora.part(s) >= 2])
        for side in sets:
            rng.shuffle(side)
        chosen, size, i = [], 0, 0
        while size < CHARS_PER_LANGUAGE and any(i < len(side) for side in sets):
            for side in sets:
                if i < len(side):
                    chosen.append(side[i])
                    size += len(side[i]) + 1
            i += 1
        if size < CHARS_PER_LANGUAGE // 4:           # a thin corpus: repeat it, the frequencies stay the same
            chosen = chosen * min(4, CHARS_PER_LANGUAGE // 4 // max(size, 1) + 1)
        out.append(units("\0".join(chosen) + "\0"))
        print("train %-8s %8d units" % (lang, len(out[-1])), file=sys.stderr)
    return out


def features(texts):
    """The n-grams we keep, and how often each language's text has them."""
    text = np.concatenate(texts)
    lang = np.repeat(np.arange(NLANG, dtype=np.int64), [len(t) for t in texts])
    total = len(text)
    grams, counts = [], []
    previous = np.zeros(total, dtype=np.int64)     # id of the (n-1)-gram, -1 when it crosses a sentence
    for n in range(1, NGRAM + 1):
        unit = np.zeros(total, dtype=np.int64)
        unit[:total - n + 1] = text[n - 1:]
        pos = np.nonzero((previous >= 0) & (unit != 0))[0]
        key = previous[pos] * 65536 + unit[pos]
        uniq, first, ids = np.unique(key, return_index=True, return_inverse=True)
        per = np.bincount(ids * NLANG + lang[pos], minlength=len(uniq) * NLANG).reshape(-1, NLANG)
        enough = per.sum(1) >= MIN_COUNT
        keep = np.zeros(len(uniq), dtype=bool)
        for k in range(NLANG):
            column = np.where(enough, per[:, k], 0)
            # an equal share of the n-grams for each length
            top = min(GRAMS_PER_LANGUAGE // NGRAM * 2 if n in (2, 3, 4) else GRAMS_PER_LANGUAGE, len(uniq))
            best = np.argpartition(column, -top)[-top:]
            keep[best[column[best] >= MIN_COUNT]] = True
        for p in pos[first[keep]]:
            grams.append(text[p:p + n].tobytes().decode("utf-16-le", "surrogatepass"))
        counts.append(per[keep])
        print("%d-grams: %d seen, %d kept" % (n, len(uniq), int(keep.sum())), file=sys.stderr)
        previous = np.full(total, -1, dtype=np.int64)
        previous[pos] = ids
    return grams, np.concatenate(counts)


def weights(counts, totals, mask):
    """uint8 weight of each n-gram and language: SCALE * ln(relative frequency / FLOOR), capped."""
    with np.errstate(divide="ignore"):
        w = SCALE * np.log(np.where(counts >= 2, counts, 0) / totals / FLOOR)
    q = np.rint(np.clip(w, 0, CAP) * mask).astype(np.uint8)
    q[q < 3] = 0
    return q


def main(work, out):
    rng = random.Random(1)
    data, s2t = corpora.load(work)
    texts = training_text(data, s2t, rng)
    grams, counts = features(texts)
    totals = np.maximum(np.array([max(int((t != 0).sum()), 1) for t in texts], dtype=np.float64), 1)
    mask = np.array([allowed_languages(g) for g in grams], dtype=np.float32)
    q = weights(counts, totals, mask)
    table = {g: q[i].tobytes() for i, g in enumerate(grams) if q[i].any()}
    size = write(out, LANGUAGES, table)
    print("%s: %d bytes, %d n-grams" % (out, size, len(table)), file=sys.stderr)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
