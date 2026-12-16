# Provenance of `icu/`

No third-party source is stored in this repository.  `build.sh` fetches it at
build time:

| what | value |
|---|---|
| project | Apple's ICU, https://github.com/apple-oss-distributions/ICU |
| tag | `ICU-76142.5.1.200` (the tag name says 76; the tree is ICU 78.1, Unicode 17.0) |
| commit | `b7321cfa96c67c5985d04e0ae7fa0f5a95e29ba7` |
| licence | Unicode License V3 and the other notices in `icu/LICENSE` of that tree |
| local changes | none |

`build.sh` also replaces four time zone files of `source/data/misc` with the
ones of tz 2026f from https://github.com/unicode-org/icu-data
(commit `6eac2f4d349d9f4a0825103bb41845d8e5ab7add`, `tzdata/icunew/2026f/44`,
Unicode License V3).

The autoconf helpers of the upstream tree (`config.guess`, `config.sub`) are
GPL with the autoconf exception.  They run while configuring, are not stored
here and are not part of any output file.

The data file `icudt78l.dat` is compiled from the CLDR, Unicode and tz sources
in that tree.  Apple's own data file is not used or copied.

`build.sh`, `tests/` are our own code (BSD-2-Clause).
