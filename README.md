# thirdparty

Third-party libraries built for the Mach-O target, as pinned source and build scripts.

**Status: started** — `icu/` builds `libicucore.A.dylib`; `cache-libs/` builds the other open-source libraries of the dyld cache (zlib, bzip2, xz, expat, libxml2, libxslt, libarchive, ncurses, libedit and more).  Status table: `development/CACHE-LIBS-OPEN.md` in https://github.com/pearOS-bsd/docs.

`langid/` is our own language identification data (CoreNLP's `langid.inv`), trained from open text.

Each project keeps its own licence.
