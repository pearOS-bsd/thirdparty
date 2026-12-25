# cache-libs

The open-source libraries that macOS keeps inside the dyld shared cache, built from the
sources Apple publishes (upstream's release where Apple publishes none) with Apple's
install names, versions and export lists, so that they can take the place of the cache's.

    sh build.sh work            # on macOS, command line tools; all libraries
    sh test.sh work             # each test program: Apple's library against ours
    sh build.sh work zlib       # one library

Use them for one program, on a Mac or on pearOS:

    DYLD_LIBRARY_PATH=$PWD/work/dst/usr/lib program

Coverage is in `work/report/*.summary`, names still missing in `work/report/*.missing`.
The measured status of every library is in the docs repository,
`development/CACHE-LIBS-OPEN.md`.  Sources: [PROVENANCE.md](PROVENANCE.md).

The `ncurses` step also compiles the terminal database (`usr/share/terminfo`) from the same source.

`compat/` holds our own declarations for the private headers the sources include, and the
few names Apple's binaries export that the published sources do not define.
