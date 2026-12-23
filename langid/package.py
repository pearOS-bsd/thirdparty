#!/usr/bin/env python3
"""usage: package.py <langid.inv> <langid-data.tar.gz>    SPDX-License-Identifier: BSD-2-Clause

The tarball the image unpacks into /usr/share: langid/langid.inv and langid/LICENSE-DATA.txt, byte for byte the same
for the same inputs.
"""
import gzip
import os
import sys
import tarfile

here = os.path.dirname(os.path.abspath(__file__))
with open(sys.argv[2], "wb") as raw, gzip.GzipFile(filename="", fileobj=raw, mode="wb", mtime=0) as gz:
    with tarfile.open(fileobj=gz, mode="w", format=tarfile.USTAR_FORMAT) as tar:
        for name, path in (("langid/LICENSE-DATA.txt", os.path.join(here, "LICENSE-DATA.txt")), ("langid/langid.inv", sys.argv[1])):
            info = tarfile.TarInfo(name)
            info.size, info.mode, info.uname, info.gname = os.path.getsize(path), 0o644, "root", "wheel"
            with open(path, "rb") as f:
                tar.addfile(info, f)
