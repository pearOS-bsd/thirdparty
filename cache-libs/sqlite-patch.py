#!/usr/bin/env python3
# Behaviour of Apple's libsqlite3 that the public amalgamation does not have.
# usage: sqlite-patch.py IN.c OUT.c ; each replacement must match exactly once.
# SPDX-License-Identifier: BSD-2-Clause
import sys

PATCHES = [
    # PRAGMA synchronous right after journal_mode=wal answers the WAL default (1), not 2
    ("returnSingleInt(v, pDb->safety_level-1);",
     "returnSingleInt(v, (!pDb->bSyncSet && pDb->pBt!=0 &&\n"
     "          sqlite3PagerGetJournalMode(sqlite3BtreePager(pDb->pBt))==PAGER_JOURNALMODE_WAL)\n"
     "          ? SQLITE_DEFAULT_WAL_SYNCHRONOUS : pDb->safety_level-1);"),
]

text = open(sys.argv[1]).read()
for old, new in PATCHES:
    if text.count(old) != 1:
        sys.exit("sqlite-patch.py: %d matches of %r" % (text.count(old), old))
    text = text.replace(old, new)
open(sys.argv[2], "w").write(text)
