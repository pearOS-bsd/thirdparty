#!/usr/bin/env python3
"""Fetch the open corpora and split them.  SPDX-License-Identifier: BSD-2-Clause

usage: corpora.py <work dir>

Sources (licences in PROVENANCE.md): Tatoeba sentence exports (CC BY 2.0 FR), the Common Voice sentence texts (CC0,
pinned commit) and, for Traditional Chinese, the character table of OpenCC (Apache-2.0, pinned commit).  A sentence's
part (train, dev, test) comes from the hash of its text, so it never depends on the order of a download.
"""

import bz2
import hashlib
import os
import subprocess
import sys
import urllib.request

from invfile import LANGUAGES

CV_REPO = "https://github.com/common-voice/common-voice"
CV_COMMIT = "a6851911d16d6b9c24454058dc5ce62ab32cbb0c"
OPENCC_URL = "https://raw.githubusercontent.com/BYVoid/OpenCC/ver.1.1.9/data/dictionary/STCharacters.txt"
TATOEBA = "https://downloads.tatoeba.org/exports/per_language/{0}/{0}_sentences.tsv.bz2"

# our code: (Tatoeba code, Common Voice directory)
SOURCES = dict(zip(LANGUAGES, [s.split(":") for s in (
    "eng:en deu:de fra:fr nld:nl ita:it spa:es dan:da fin:fi nob:nb-NO pol:pl por:pt swe:sv-SE hrv:hr ces:cs hun:hu isl:is "
    "ron:ro slk:sk tur:tr vie:vi jpn:ja cmn:zh-CN cmn:zh-TW yue:yue kor:ko rus:ru ukr:uk bul:bg ara:ar urd:ur pes:fa heb:he "
    "ell:el tha:th hin:hi mar:mr").split()]))


def part(text):
    """0 test, 1 dev, 2.. train"""
    return hashlib.sha1(text.encode("utf-8", "replace")).digest()[0] % 16


def fetch(url, path):
    if not os.path.exists(path):
        req = urllib.request.Request(url, headers={"User-Agent": "langid-builder"})
        with urllib.request.urlopen(req, timeout=600) as r, open(path + ".part", "wb") as f:
            while True:
                chunk = r.read(1 << 20)
                if not chunk:
                    break
                f.write(chunk)
        os.rename(path + ".part", path)
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def common_voice(work):
    top = os.path.join(work, "common-voice")
    if not os.path.isdir(top):
        subprocess.check_call(["git", "clone", "-q", "--filter=blob:none", "--no-checkout", CV_REPO, top])
        subprocess.check_call(["git", "-C", top, "sparse-checkout", "set", "server/data"])
        subprocess.check_call(["git", "-C", top, "checkout", "-q", CV_COMMIT])
    return os.path.join(top, "server", "data")


def cv_sentences(data, name):
    d = os.path.join(data, name)
    for fn in sorted(os.listdir(d)):
        if fn.endswith(".txt"):
            with open(os.path.join(d, fn), encoding="utf-8", errors="replace") as f:
                for line in f:
                    yield line.strip()


def load(work):
    """{language: (tatoeba sentences, common voice sentences)}, and the Simplified to Traditional table."""
    os.makedirs(os.path.join(work, "tatoeba"), exist_ok=True)
    cv = common_voice(work)
    manifest = []
    tato = {}
    for code3 in sorted({s[0] for s in SOURCES.values()}):
        path = os.path.join(work, "tatoeba", code3 + ".tsv.bz2")
        manifest.append("%s  tatoeba/%s.tsv.bz2" % (fetch(TATOEBA.format(code3), path), code3))
        with bz2.open(path, "rt", encoding="utf-8", errors="replace") as f:
            tato[code3] = [line.rstrip("\n").split("\t", 2)[-1].strip() for line in f]
    stc = os.path.join(work, "STCharacters.txt")
    manifest.append("%s  STCharacters.txt" % fetch(OPENCC_URL, stc))
    s2t = {}
    with open(stc, encoding="utf-8") as f:
        for line in f:
            simp, trad = line.rstrip("\n").split("\t")
            if trad.split()[0] != simp:
                s2t[ord(simp)] = trad.split()[0]
    with open(os.path.join(work, "sources.sha256"), "w") as f:
        f.write("\n".join(manifest + ["common-voice commit " + CV_COMMIT]) + "\n")

    out = {}
    cv_all = {lang: [s for s in cv_sentences(cv, src[1]) if s] for lang, src in SOURCES.items()}
    # Tatoeba's Mandarin mixes both scripts: the characters only one of the two Common Voice sets uses decide
    hans = set("".join(cv_all["zh-Hans"]))
    hant = set("".join(cv_all["zh-Hant"]))
    only_s, only_t = hans - hant, hant - hans
    for lang, src in SOURCES.items():
        t = tato[src[0]]
        if src[0] == "cmn":
            want, other = (only_s, only_t) if lang == "zh-Hans" else (only_t, only_s)
            t = [s for s in t if len(want.intersection(s)) > len(other.intersection(s))]
        out[lang] = (t, cv_all[lang])
    return out, s2t


if __name__ == "__main__":
    data, _ = load(sys.argv[1])
    for lang, (t, c) in data.items():
        print(lang, len(t), sum(map(len, t)), len(c), sum(map(len, c)))
