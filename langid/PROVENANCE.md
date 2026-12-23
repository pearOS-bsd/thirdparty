# Provenance of `langid/`

The code is our own (BSD-2-Clause).  No Apple file, table or probability is stored here or used for training: from
`liblangid.dylib` and CoreNLP only the file format and the calling behaviour are taken (`FORMAT.md`).

| training text | licence | pinned by |
|---|---|---|
| Tatoeba per language sentence exports, https://downloads.tatoeba.org/exports/per_language/ | CC BY 2.0 FR | SHA-256 of the download of 2026-12-23 (`SOURCES.sha256`); Tatoeba replaces the files weekly |
| Common Voice sentence texts, https://github.com/common-voice/common-voice `server/data` | CC0 1.0 (the repository's README: "the majority" of the sentences; its code is MPL-2.0 and is not used) | commit `a6851911d16d6b9c24454058dc5ce62ab32cbb0c` |
| OpenCC `data/dictionary/STCharacters.txt` (Simplified to Traditional) | Apache-2.0 | tag `ver.1.1.9` |

Test only (never trained on, not stored): the Universal Declaration of Human Rights from
https://github.com/eric-muller/udhr, commit `e6a1b6f8cb048fba115d6b81bab47875a4eca0d8`.

The released data file is distributed under CC BY 2.0 FR (`LICENSE-DATA.txt`, shipped next to it).
