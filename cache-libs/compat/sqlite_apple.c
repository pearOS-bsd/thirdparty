/*
 * Private calls of Apple's libsqlite3, written from the behaviour of the macOS 26.7.2
 * library (disassembly).  build.sh compiles SQLite's amalgamation through this file, so
 * that the calls reach the library's internals as Apple's do.
 * SPDX-License-Identifier: BSD-2-Clause
 */
#include "sqlite3.c"

/* test_intarray.c (public domain, SQLite's tree): the intarray virtual table Apple exports */
#include "test_intarray.c"

#include <copyfile.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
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

/*
 * Apple's SQLite Encryption Extension.  Apple turns it on only for a process that has
 * the entitlement com.apple.private.sqlite.sqlite-encryption; for every other process
 * these calls answer SQLITE_MISUSE and do nothing.  The page codec behind the
 * entitlement is not written here, so this library behaves as Apple's does without it:
 * it never takes a key, and never writes a database that looks encrypted but is not.
 */
int sqlite3_key(sqlite3 *, const void *, int);
int sqlite3_key_v2(sqlite3 *, const char *, const void *, int);
int sqlite3_rekey(sqlite3 *, const void *, int);
int sqlite3_rekey_v2(sqlite3 *, const char *, const void *, int);
void sqlite3_activate_see(const char *);

int
sqlite3_key_v2(sqlite3 *db, const char *name, const void *key, int n)
{
	int rc = sqlite3_initialize();

	(void)db; (void)name; (void)key; (void)n;
	return rc != SQLITE_OK ? rc : SQLITE_MISUSE;
}

int
sqlite3_key(sqlite3 *db, const void *key, int n)
{
	return sqlite3_key_v2(db, 0, key, n);
}

int
sqlite3_rekey_v2(sqlite3 *db, const char *name, const void *key, int n)
{
	int rc = sqlite3_initialize();

	(void)name; (void)key; (void)n;
	if (rc == SQLITE_OK)
		rc = SQLITE_MISUSE;
	db->errCode = rc;
	return rc;
}

int
sqlite3_rekey(sqlite3 *db, const void *key, int n)
{
	return sqlite3_rekey_v2(db, 0, key, n);
}

void
sqlite3_activate_see(const char *phrase)
{
	(void)phrase;
	(void)sqlite3_initialize();
}

/* The carray() table for one connection. */
int sqlite3_carray_init(sqlite3 *);

int
sqlite3_carray_init(sqlite3 *db)
{
	if (!sqlite3SafetyCheckOk(db))
		return SQLITE_MISUSE_BKPT;
	return sqlite3CarrayRegister(db) != 0 ? SQLITE_OK : SQLITE_NOMEM;
}

/* Nothing to purge: Apple's is empty too. */
void _sqlite3_purgeEligiblePagerCacheMemory(void);
void _sqlite_auto_trace(void *, const char *);
void _sqlite_auto_profile(void *, const char *, sqlite3_uint64);

void
_sqlite3_purgeEligiblePagerCacheMemory(void)
{
}

void
_sqlite_auto_trace(void *arg, const char *sql)
{
	fprintf(stderr, "TraceSQL(%p): %s\n", arg, sql);
}

void
_sqlite_auto_profile(void *arg, const char *sql, sqlite3_uint64 ns)
{
	(void)arg;
	fprintf(stderr, "Query: %s\n Execution Time: %llu ms\n", sql, (unsigned long long)(ns / 1000000));
}

/*
 * How many free pages an auto-vacuum gives back at a commit: none while a small free
 * list (under 32 MiB) is less than 15 % of the file, a fifth of the free pages while
 * more than 40 % of the file is in use, else free minus used pages.
 */
static unsigned
pearAutovacPages(void *arg, const char *name, unsigned pages, unsigned nfree, unsigned size)
{
	double used;

	(void)arg; (void)name;
	if (nfree == 0)
		return 0;
	used = (double)(pages - nfree) / (double)pages;
	if (nfree * size <= 0x1ffffff && used > 0.85)
		return 0;
	if (used > 0.4)
		return (unsigned)(nfree * 0.2);
	return nfree - (pages - nfree);
}

int _sqlite3_maintain_load_factor(sqlite3 *, const char *);

static int
pearPragma(sqlite3 *db, const char *name, const char *what, int *value)
{
	char *sql = name != NULL ? sqlite3_mprintf("PRAGMA %Q.%s", name, what) : sqlite3_mprintf("PRAGMA %s", what);
	__block int got = 0;
	int rc;

	if (value != NULL)
		rc = sqlite3_exec_b(db, sql, ^(sqlite3_stmt *row) { got = sqlite3_column_int(row, 0); return 0; });
	else
		rc = sqlite3_exec(db, sql, 0, 0, 0);
	sqlite3_free(sql);
	if (value != NULL)
		*value = got;
	return rc;
}

/* Keep the file compact: full auto-vacuum with Apple's page count at each commit. */
int
_sqlite3_maintain_load_factor(sqlite3 *db, const char *name)
{
	int mode = 0, rc;

	rc = pearPragma(db, name, "auto_vacuum", &mode);
	if (rc != SQLITE_OK)
		return rc;
	if (mode != 1) {
		rc = pearPragma(db, name, "auto_vacuum=1", NULL);
		if (rc != SQLITE_OK)
			return rc;
		if (mode == 0) {	/* a database without auto-vacuum needs a VACUUM to get it */
			char *sql = name != NULL ? sqlite3_mprintf("VACUUM %Q", name) : sqlite3_mprintf("VACUUM");

			rc = sqlite3_exec(db, sql, 0, 0, 0);
			sqlite3_free(sql);
			if (rc != SQLITE_OK)
				return rc;
		}
	}
	return sqlite3_autovacuum_pages(db, pearAutovacPages, 0, 0);
}

/* The unix VFS file of a database, or NULL when another VFS holds it. */
static unixFile *
pearUnixFile(sqlite3 *db, const char *name)
{
	sqlite3_file *f = NULL;

	if (sqlite3_file_control(db, name, SQLITE_FCNTL_FILE_POINTER, &f) != SQLITE_OK ||
	    f == NULL || f->pMethods == NULL || f->pMethods->xRead != unixRead)
		return NULL;
	return (unixFile *)f;
}

/* Does process pid hold a lock that conflicts with this one?  1, 0, or -1 on error. */
static int
pearLockedBy(pid_t pid, int fd, short type, off_t start, off_t len)
{
	struct flock l;

	memset(&l, 0, sizeof(l));
	l.l_type = type;
	l.l_whence = SEEK_SET;
	l.l_start = start;
	l.l_len = len;
	l.l_pid = pid;
	if (osFcntl(fd, F_GETLKPID, &l) == -1)
		return -1;
	return l.l_type != F_UNLCK;
}

/* 1: pid holds a lock on the database; 0: it does not; 3: empty file; -1: unknown. */
static int
pearLockState(unixFile *f, pid_t pid)
{
	unsigned char head[100];
	ssize_t n;
	int r = 0;

	if (f->h < 0)
		return -1;
	n = pread(f->h, head, sizeof(head), 0);
	if (n != 0 && (n != (ssize_t)sizeof(head) || memcmp(head, "SQLite format 3", 16) != 0))
		return 2;
	if (pearLockedBy(pid, f->h, F_RDLCK, SHARED_FIRST, SHARED_SIZE) != 0)
		return 1;
	if (n == (ssize_t)sizeof(head) && head[18] == 2) {	/* WAL: the locks are on the -shm file */
		char *shm = sqlite3_mprintf("%s-shm", f->zPath);
		int fd, byte;

		if (shm == NULL)
			return -1;
		fd = open(shm, O_RDONLY);
		if (fd < 0) {
			int gone = errno == ENOENT;

			sqlite3_free(shm);
			if (!gone)
				return -1;
		} else {
			for (byte = 122; byte >= 120 && r == 0; byte--)
				r = pearLockedBy(pid, fd, F_RDLCK, byte, 1);
			close(fd);
			sqlite3_free(shm);
		}
	} else {
		r = pearLockedBy(pid, f->h, F_RDLCK, PENDING_BYTE, 1);
		if (r == 0)
			r = pearLockedBy(pid, f->h, F_RDLCK, PENDING_BYTE + 1, 1);
		if (r == 0)
			r = pearLockedBy(pid, f->h, F_WRLCK, SHARED_FIRST, SHARED_SIZE);
	}
	if (r != 0)
		return r < 0 ? -1 : 1;
	return n == 0 ? 3 : 0;
}

int _sqlite3_lockstate(const char *, pid_t);

int
_sqlite3_lockstate(const char *path, pid_t pid)
{
	sqlite3 *db = NULL;
	unixFile *f;
	int state = -1;

	if (openDatabase(path, &db, SQLITE_OPEN_READONLY, 0) == SQLITE_OK) {
		sqlite3_db_config(db, SQLITE_DBCONFIG_NO_CKPT_ON_CLOSE, 1, 0);
		if ((f = pearUnixFile(db, 0)) != NULL)
			state = pearLockState(f, pid);
	}
	sqlite3_close(db);
	return state;
}

/*
 * A copy of the database files (database, -wal, -journal) made with copyfile(), so a
 * clone where the file system can, while a read transaction holds the source still.
 * No file of the copy may exist.
 */
int _sqlite3_db_clone(sqlite3 *, const char *, const char *, int);

int
_sqlite3_db_clone(sqlite3 *db, const char *name, const char *dest, int flags)
{
	static const char *const suffix[] = { "", "-wal", "-journal" };
	sqlite3 *lock = NULL;
	unixFile *f;
	int i, made = 0, rc = SQLITE_OK, i_db;

	if (!sqlite3SafetyCheckOk(db))
		return SQLITE_MISUSE_BKPT;
	sqlite3_mutex_enter(db->mutex);
	for (i_db = db->nDb - 1; i_db >= 0; i_db--) {
		if (sqlite3DbIsNamed(db, i_db, name != NULL ? name : "main"))
			break;
	}
	f = i_db >= 0 && db->aDb[i_db].pBt != NULL ? pearUnixFile(db, db->aDb[i_db].zDbSName) : NULL;
	if (i_db < 0 || db->aDb[i_db].pBt == NULL) {
		rc = SQLITE_ERROR;
	} else if (f == NULL || dest == NULL) {
		rc = SQLITE_MISUSE_BKPT;
	} else if (f->zPath == NULL) {
		rc = SQLITE_IOERR;
	}
	if (rc != SQLITE_OK)
		goto out;
	rc = openDatabase(f->zPath, &lock, SQLITE_OPEN_READONLY, 0);
	if (rc == SQLITE_OK)
		rc = sqlite3_exec(lock, "BEGIN DEFERRED; PRAGMA schema_version", 0, 0, 0);
	if (rc == SQLITE_CANTOPEN) {	/* a WAL database may need to be opened for writing */
		sqlite3_close(lock);
		lock = NULL;
		rc = openDatabase(f->zPath, &lock, SQLITE_OPEN_READWRITE, 0);
		if (rc == SQLITE_OK)
			rc = sqlite3_exec(lock, "BEGIN DEFERRED; PRAGMA schema_version", 0, 0, 0);
	}
	for (i = 0; rc == SQLITE_OK && i < 3; i++) {
		char *from = sqlite3_mprintf("%s%s", f->zPath, suffix[i]);
		char *to = sqlite3_mprintf("%s%s", dest, suffix[i]);

		if (from == NULL || to == NULL) {
			rc = SQLITE_NOMEM_BKPT;
		} else if (access(from, R_OK) != 0 && errno == ENOENT) {
			if (i == 0) {
				storeLastErrno(f, errno);
				rc = SQLITE_IOERR;
			}
		} else if (access(to, F_OK) == 0) {
			storeLastErrno(f, EEXIST);
			rc = SQLITE_IOERR;
		} else if (copyfile(from, to, 0, flags != 0 ? (copyfile_flags_t)flags : (COPYFILE_CLONE | COPYFILE_DATA)) != 0) {
			if (errno == ENOMEM) {
				rc = SQLITE_NOMEM_BKPT;
			} else {
				if (errno == 0)
					sqlite3_log(SQLITE_WARNING, "copyfile returned unsuccessfully without setting errno, assuming target path was inaccessible");
				storeLastErrno(f, errno != 0 ? errno : ENOENT);
				rc = SQLITE_IOERR;
			}
		} else {
			made |= 1 << i;
		}
		sqlite3_free(from);
		sqlite3_free(to);
	}
	if (rc != SQLITE_OK) {	/* take away what this call made */
		for (i = 0; i < 3; i++) {
			char *to;

			if ((made & (1 << i)) != 0 && (to = sqlite3_mprintf("%s%s", dest, suffix[i])) != NULL) {
				unlink(to);
				sqlite3_free(to);
			}
		}
	}
	sqlite3_close(lock);
	db->iSysErrno = f->lastErrno;
out:
	db->errCode = rc;
	sqlite3_mutex_leave(db->mutex);
	return rc;
}

static int
pearBackup(sqlite3 *to, sqlite3 *from, const char *name)
{
	sqlite3_backup *backup = sqlite3_backup_init(to, "main", from, name);

	if (backup == NULL)
		return sqlite3_errcode(to);
	sqlite3_backup_step(backup, -1);
	return sqlite3_backup_finish(backup);
}

/*
 * A copy at dest: a clone of the files where that works, else page by page with the
 * backup calls.  A dest that is not a database is replaced by the source file.
 */
int _sqlite3_db_copy(const char *, sqlite3 *, const char *);

int
_sqlite3_db_copy(const char *dest, sqlite3 *db, const char *name)
{
	const char *z = name != NULL ? name : "main";
	sqlite3 *copy = NULL;
	sqlite3_backup *backup;
	int rc;

	rc = _sqlite3_db_clone(db, name, dest, SQLITE_OPEN_EXRESCODE);
	if (rc == SQLITE_OK || rc == SQLITE_BUSY)
		return rc;
	rc = openDatabase(dest, &copy, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, 0);
	if (rc != SQLITE_OK) {
		sqlite3_close(copy);
		return rc;
	}
	rc = pearBackup(copy, db, z);
	if (rc == SQLITE_NOTADB || rc == SQLITE_INTERNAL) {
		unixFile *to = pearUnixFile(copy, "main");

		/* not a database: empty the file, then copy into it (Apple copies from the main one only) */
		if (sqlite3StrICmp("main", z) != 0 || to == NULL)
			rc = SQLITE_ERROR;
		else if (ftruncate(to->h, 0) != 0)
			rc = SQLITE_IOERR;
		else {
			sqlite3_close(copy);
			copy = NULL;
			rc = openDatabase(dest, &copy, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, 0);
			if (rc == SQLITE_OK)
				rc = pearBackup(copy, db, z);
		}
	}
	sqlite3_close(copy);
	return rc;
}
