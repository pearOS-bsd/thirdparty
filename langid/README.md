# langid: our own /usr/share/langid/langid.inv

The data CoreNLP's `liblangid` uses to say which language a text is in (`CFStringTokenizerCopyBestStringLanguage`,
`NSLinguisticTagger`).  On a Mac it is a closed Apple model; this one is trained from open text for the same 36 languages,
in Apple's file format (`FORMAT.md`), so Apple's own reader loads it.  `NLLanguageRecognizer` uses another model and is not
covered.

    python3 train.py work langid.inv        # downloads the corpora into work/, needs numpy, about 4 GB of memory
    python3 package.py langid.inv langid-data-1.tar.gz

The image takes the release `langid-1` of this repository (iso `build.sh`, `LANGID=own`; `LANGID=mac` uses the Mac's file).

| file | what |
|---|---|
| `invfile.py` | writer and reader of the format, model of the scoring |
| `corpora.py` | download, pinned commits, train / dev / test split by hash of the sentence |
| `train.py` | the weights: capped logarithm of each n-gram's relative frequency, n-grams with foreign letters removed |
| `testset.py`, `measure.py` | test strings (held out text and the UDHR, four lengths) and the comparison |
| `tests/selftest.py` | writer against reader (CI) |
| `tests/langprobe.sh` | answers of Apple's reader, on a Mac (`APPLE_FRAMEWORKS_ROOT`) |

## Measured (2026-12-23)

`langid.inv` sha256 `cef18a4934e065c11043238d731ecffe3f7dac6bac4d414e1a23453ea2c585ce`, 704 892 n-grams, 27 393 576 bytes.
10 800 strings: 36 languages x 4 lengths x (50 held out Tatoeba / Common Voice sentences + 25 from the UDHR).  Apple's reader
on macOS 26.7.2 with the Mac's file and with ours (`CFStringTokenizerCopyBestStringLanguage`; `NSLinguisticTagger` gives the
same overall figures).  The lab VM (FreeBSD + darwinator, Apple's libraries) gives the same 10 800 answers with our file as
the Mac does.

| strings | same answer as the Mac | Mac's file right | ours right |
|---|---|---|---|
| all | **89.2 %** | 85.9 % | 90.0 % |
| one word | 67.9 % | 62.2 % | 73.6 % |
| about 3 words | 92.2 % | 89.9 % | 93.1 % |
| a sentence | 96.8 % | 94.2 % | 96.0 % |
| long (250+ characters) | 99.9 % | 97.2 % | 97.2 % |

Korean, Hebrew, Greek and Thai are decided by their script (100 %); without these four the agreement is about 87.9 %.
Lowest: Bulgarian 72.7 %, Danish 77.7 %, Marathi 78.3 %, Norwegian 79.0 %, Ukrainian 79.7 % (for bg, mr, uk ours is right
far more often than the Mac's file).  Where ours is right less often than the Mac: Norwegian (75.3 against 75.7 %), Italian
(86.0 against 87.0 %).  Cantonese (`yue-Hant`) is never answered as such by either file through CoreNLP (it comes out as
`zh-Hant`).

The floor and cap of the weights were chosen on the dev set, partly by agreement with the Mac's answers on it.  No answer of
the Mac and nothing of its file is used in training.  A discriminative fit of the weights was more accurate (92.6 % on our
model of the reader, against 91.8 %) and less like the Mac (88.0 %), so it is not used.
