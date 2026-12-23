# The langid.inv format (macOS 26.7.2, 25G332)

Evidence: `/usr/lib/liblangid.dylib` of the x86_64h shared cache (sha256 of the extracted image
`2f370b76feae50e904ffe48ad22ac947a00452977384af195e2d70e8404bf641`), decompiled with Ghidra (`_langid_env_create`,
`_langid_consume_string`, `_langid_identify`); CoreNLP from the same cache; lldb on the Mac VM.  This file holds format
facts only.  No content of Apple's file is in this repository.

## Who reads it

| API | reads langid.inv |
|---|---|
| `CFStringTokenizerCopyBestStringLanguage` | yes: CoreNLP `NLLangid::copyLanguageString` -> `identifyLanguage` -> `liblangid` |
| `NSLinguisticTagger dominantLanguage` (orthography) | yes, the same path |
| `NLLanguageRecognizer` | **no**: a different model (`LanguageIdentifierModel`, Montreal); not replaced by this work |

`liblangid` opens `/usr/share/langid/langid.inv`, or `langid_base.inv` when that is missing.  With the environment variable
`APPLE_FRAMEWORKS_ROOT` it opens `$APPLE_FRAMEWORKS_ROOT/` followed by the same path (used to measure our file).

## Layout (little endian)

| offset | what | read by liblangid |
|---|---|---|
| 0x00 | `lang` | no |
| 0x04 | u32 version, 1 | yes (asserted) |
| 0x08 | u32 0xa0, the first score vector | no |
| 0x0c | u32, close to the end of the vectors | no |
| 0x10 | u32 offset of the trie section | yes |
| 0x14 | u32 size of the trie section | yes |
| 0x18, 0x1c | u32 offset and size of a second trie section | no (ours is empty) |
| 0x20 | u32 number of languages (36; at most 36) | yes |
| 0x24 | the language codes, NUL terminated | yes |
| then | score vectors: one byte per language | through the trie |

Languages, in order: en de fr nl it es da fi nb pl pt sv hr cs hu is ro sk tr vi ja zh-Hans zh-Hant yue-Hant ko ru uk bg ar ur
fa he el th hi mr.  CoreNLP relies on the order of ja, zh-Hans, zh-Hant (indexes 20 to 22).

Trie section: u32 `0x74726965`, u32 0x10, u32 0x10101, u32 number of states, then nodes of 8 bytes `{u32 check, i32 base}`.
Double array over bytes: state 1 is the root; `t = base[s] + byte + 1` is a child of `s` when `check[t] == s`.  Node `base[t]`
with `check == t` marks a key ending in state `t`; its `base` field is minus the file offset of the key's score vector.
The reader checks no bounds.

## Scoring

The text is taken as UTF-16LE, not case folded, not normalised.  At each of the first 400 code units the trie is walked over
the bytes that follow; every key that is a prefix (at most 8) adds its vector to the per-language sums (u32).  The largest
sum wins, the first language on a tie, none when all are 0.  In Apple's file the keys are n-grams of 1 to 5 code units.

CoreNLP adds its own rules around this: Chinese, Japanese and Korean text is partly decided by script, `yue-Hant` comes out as
`zh-Hant`, and `copyPossibleLanguageStrings` returns up to 3 languages.
