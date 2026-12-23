#!/usr/bin/env python3
"""The writer and the model of the reader agree on a small table.  SPDX-License-Identifier: BSD-2-Clause"""
import os
import random
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import invfile

langs = invfile.LANGUAGES
rng = random.Random(3)
alphabet = "abcdefgh \u00e9\u0103\u4e2d\u6587\u00ff\u0100"
table = {}
for _ in range(3000):
    gram = "".join(rng.choice(alphabet) for _ in range(rng.randrange(1, 6)))
    table[gram] = bytes(rng.randrange(0, 256) if rng.random() < .2 else 0 for _ in langs)
with tempfile.TemporaryDirectory() as tmp:
    path = os.path.join(tmp, "langid.inv")
    invfile.write(path, langs, table)
    reader = invfile.Reader(path)
    assert reader.languages == langs
    for _ in range(300):
        text = "".join(rng.choice(alphabet + "xyz") for _ in range(rng.randrange(0, 60)))
        want = [0] * len(langs)
        for i in range(len(text)):
            for n in range(1, 6):
                if i + n <= len(text) and text[i:i + n] in table:
                    for k, w in enumerate(table[text[i:i + n]]):
                        want[k] += w
        assert reader.scores(text) == want, repr(text)
print("ok: %d keys" % len(table))
