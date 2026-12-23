/*
 * Private calls of Apple's libsqlite3, written from the behaviour of the macOS 26.7.2
 * library (disassembly).  build.sh compiles SQLite's amalgamation through this file, so
 * that the calls reach the library's internals as Apple's do.
 * SPDX-License-Identifier: BSD-2-Clause
 */
#include "sqlite3.c"

/* test_intarray.c (public domain, SQLite's tree): the intarray virtual table Apple exports */
#include "test_intarray.c"

#include <string.h>
#include <unistd.h>

int _sqlite3_db_truncate(sqlite3 *, const char *);
int _sqlite3_db_copy_compact(const char *, sqlite3 *, const char *);
int _sqlite3_integrity_check(const char *);
int (*_sqlite3_system_busy_handler(void))(void *, int);
int sqlite3_bind_blob_b(sqlite3_stmt *, int, const void *, int, void (^)(const void *));
int sqlite3_bind_text_b(sqlite3_stmt *, int, const char *, int, void (^)(const void *));
int sqlite3_exec_b(sqlite3 *, const char *, int (^)(sqlite3_stmt *));

/* Empty the database: the documented RESET_DATABASE way, then a passive checkpoint. */
int
_sqlite3_db_truncate(sqlite3 *db, const char *name)
{
	char *sql = NULL;
	int rc;

	if (name != NULL) {
		if (sqlite3_initialize() != SQLITE_OK || (sql = sqlite3_mprintf("VACUUM %s", name)) == NULL)
			return SQLITE_NOMEM;
	}
	sqlite3_exec(db, "SELECT 1 FROM sqlite_master LIMIT 1", 0, 0, 0);
	rc = sqlite3_db_config(db, SQLITE_DBCONFIG_RESET_DATABASE, 1, 0);
	if (rc != SQLITE_OK) {
		sqlite3_free(sql);
		return rc;
	}
	rc = sqlite3_exec(db, sql != NULL ? sql : "VACUUM", 0, 0, 0);
	sqlite3_free(sql);
	{
		int off = sqlite3_db_config(db, SQLITE_DBCONFIG_RESET_DATABASE, 0, 0);

		if (rc != SQLITE_OK)
			return rc;
		if (off != SQLITE_OK)
			return off;
	}
	return sqlite3_wal_checkpoint_v2(db, name != NULL ? name : "main", SQLITE_CHECKPOINT_PASSIVE, 0, 0);
}

/* VACUUM INTO a new file; a copy of a WAL database is put into WAL mode too. */
int
_sqlite3_db_copy_compact(const char *dest, sqlite3 *db, const char *name)
{
	const char *z = name != NULL ? name : "main";
	sqlite3 *copy = NULL;
	int i, rc, wal, flags;
	char *sql;

	sqlite3_mutex_enter(db->mutex);
	for (i = db->nDb - 1; i >= 0; i--) {
		if (sqlite3DbIsNamed(db, i, z))
			break;
	}
	if (i < 0) {
		sqlite3ErrorWithMsg(db, SQLITE_ERROR, "invalid database name \"%s\"", name);
		sqlite3_mutex_leave(db->mutex);
		return SQLITE_ERROR;
	}
	sql = sqlite3MPrintf(db, "VACUUM \"%w\" INTO '%q'", z, dest);
	rc = sqlite3_exec(db, sql, 0, 0, 0);
	sqlite3DbFree(db, sql);
	wal = sqlite3PagerGetJournalMode(sqlite3BtreePager(db->aDb[i].pBt)) == PAGER_JOURNALMODE_WAL;
	flags = (db->openFlags & ~(SQLITE_OPEN_READONLY | SQLITE_OPEN_CREATE)) | SQLITE_OPEN_READWRITE;
	sqlite3_mutex_leave(db->mutex);
	if (rc != SQLITE_OK || !wal)
		return rc;
	rc = openDatabase(dest, &copy, flags, 0);
	if (rc == SQLITE_OK) {
		rc = sqlite3_exec(copy, "PRAGMA journal_mode=wal", 0, 0, 0);
		sqlite3_exec(copy, "PRAGMA user_version", 0, 0, 0);
	}
	sqlite3_close(copy);
	return rc;
}

/* PRAGMA integrity_check, where unused pages ("... is never used") do not count. */
int
_sqlite3_integrity_check(const char *path)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	int rc;

	rc = openDatabase(path, &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, 0);
	if (rc != SQLITE_OK)
		goto out;
	rc = sqlite3_prepare_v2(db, "PRAGMA integrity_check", -1, &stmt, 0);
	if (rc != SQLITE_OK)
		goto out;
	while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
		const char *text = (const char *)sqlite3_column_text(stmt, 0);
		const char *p = text;

		while (p != NULL && *p != '\0') {
			const char *end = strchr(p, '\n');
			size_t n;

			if (end == NULL)
				end = p + strlen(p);
			n = (size_t)(end - p);
			if (strncmp("ok", p, n) == 0) {
				rc = SQLITE_OK;
				goto out;
			}
			if (strncmp("*** ", p, 4) != 0 &&
			    !(n >= 14 && strncmp(" is never used", end - 14, 14) == 0)) {
				sqlite3_log(SQLITE_CORRUPT, "Integrity check failed: %s", text);
				rc = SQLITE_CORRUPT;
				goto out;
			}
			p = *end != '\0' ? end + 1 : end;
		}
	}
out:
	sqlite3_finalize(stmt);
	sqlite3_close(db);
	if ((rc & ~1) == SQLITE_ROW)
		return SQLITE_OK;
	return rc == SQLITE_NOTADB ? SQLITE_CORRUPT : rc;
}

/*
 * The busy handler of the system: try again until the connection's busy timeout has
 * passed since the first call.  The argument is the connection.
 */
static int
pearSystemBusy(void *arg, int count)
{
	sqlite3 *db = arg;
	sqlite3_int64 now = 0, *start;

	sqlite3OsCurrentTimeInt64(db->pVfs, &now);
	start = sqlite3_get_clientdata(db, "pear.busy.start");
	if (count == 0 || start == NULL) {
		if (start == NULL) {
			start = sqlite3_malloc(sizeof(*start));
			if (start == NULL || sqlite3_set_clientdata(db, "pear.busy.start", start, sqlite3_free) != SQLITE_OK)
				return 0;
		}
		*start = now;
		return 1;
	}
	if (now - *start < 0 || now - *start > db->busyTimeout)
		return 0;
	usleep(1000);
	return 1;
}

int
(*_sqlite3_system_busy_handler(void))(void *, int)
{
	return pearSystemBusy;
}

/* Bind with a block as destructor: SQLite takes a copy, the buffer is given back at once. */
static int
pearBindBlock(sqlite3_stmt *stmt, int i, const void *data, int n, void (^done)(const void *), int text)
{
	int rc;

	if (done == (void (^)(const void *))0 || done == (void (^)(const void *))-1)
		return text ? sqlite3_bind_text(stmt, i, data, n, (void (*)(void *))done)
		    : sqlite3_bind_blob(stmt, i, data, n, (void (*)(void *))done);
	rc = text ? sqlite3_bind_text(stmt, i, data, n, SQLITE_TRANSIENT)
	    : sqlite3_bind_blob(stmt, i, data, n, SQLITE_TRANSIENT);
	done(data);
	return rc;
}

int
sqlite3_bind_blob_b(sqlite3_stmt *stmt, int i, const void *data, int n, void (^done)(const void *))
{
	if (n < 0) {
		if (done != (void (^)(const void *))0 && done != (void (^)(const void *))-1)
			done(data);
		return SQLITE_MISUSE_BKPT;
	}
	return pearBindBlock(stmt, i, data, n, done, 0);
}

int
sqlite3_bind_text_b(sqlite3_stmt *stmt, int i, const char *data, int n, void (^done)(const void *))
{
	return pearBindBlock(stmt, i, data, n, done, 1);
}

/* sqlite3_exec() that hands each row to the block as the statement itself. */
int
sqlite3_exec_b(sqlite3 *db, const char *sql, int (^row)(sqlite3_stmt *))
{
	sqlite3_stmt *stmt = NULL;
	int rc = SQLITE_OK;

	if (!sqlite3SafetyCheckOk(db))
		return SQLITE_MISUSE_BKPT;
	if (sql == NULL)
		sql = "";
	sqlite3_mutex_enter(db->mutex);
	sqlite3Error(db, SQLITE_OK);
	while (rc == SQLITE_OK && sql[0] != '\0') {
		stmt = NULL;
		rc = sqlite3_prepare_v2(db, sql, -1, &stmt, &sql);
		if (rc != SQLITE_OK || stmt == NULL) {
			continue;
		}
		if (row != NULL) {
			int step;

			do {
				step = sqlite3_step(stmt);
				if (step != SQLITE_ROW && !(step == SQLITE_DONE && (db->flags & SQLITE_NullCallback)))
					break;
				if (row(stmt) != 0) {
					rc = SQLITE_ABORT;
					break;
				}
			} while (step == SQLITE_ROW);
		} else {
			while (sqlite3_step(stmt) == SQLITE_ROW)
				;
		}
		if (rc == SQLITE_ABORT) {
			sqlite3_finalize(stmt);
			stmt = NULL;
			sqlite3Error(db, SQLITE_ABORT);
			break;
		}
		rc = sqlite3_finalize(stmt);
		stmt = NULL;
		while (sqlite3Isspace(sql[0]))
			sql++;
	}
	sqlite3_finalize(stmt);
	rc = sqlite3ApiExit(db, rc);
	sqlite3_mutex_leave(db->mutex);
	return rc;
}
