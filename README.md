# thirdparty

Third-party libraries built for the Mach-O target, as pinned source and build scripts.

**Status: started** — `icu/` builds `libicucore.A.dylib`; the other libraries are planned.  It is one piece of a cache of our own for pearOS (see `docs/development/CACHE-LIBRARIES.md` in https://github.com/pearOS-bsd/docs).

`langid/` is our own language identification data (CoreNLP's `langid.inv`), trained from open text.

Each project keeps its own licence.
