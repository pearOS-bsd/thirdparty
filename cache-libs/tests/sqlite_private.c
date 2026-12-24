/* Apple's private sqlite3 calls, looked up at run time (the SDK's stub does not list them all). */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>
#include <sys/wait.h>
#include <sqlite3.h>
static void *need(const char *name) {
	void *p = dlsym(RTLD_DEFAULT, name);
	if (!p) { printf("no %s\n", name); exit(1); }
	return p;
}
static void show(sqlite3 *db, const char *sql) {
	sqlite3_stmt *s = NULL;
	if (sqlite3_prepare_v2(db, sql, -1, &s, 0)) { printf("%s: %s\n", sql, sqlite3_errmsg(db)); return; }
	while (sqlite3_step(s) == SQLITE_ROW) { for (int i = 0; i < sqlite3_column_count(s); i++) printf("%s ", sqlite3_column_text(s, i)); printf("\n"); }
	sqlite3_finalize(s);
}
static void copy_state(const char *p) { sqlite3 *d; sqlite3_open(p, &d); show(d, "select count(*) from t"); show(d, "pragma journal_mode"); sqlite3_close(d); }
static void gone(void) {
	const char *n[] = { "cl-a.db", "cl-a.db-wal", "cl-a.db-shm", "cl-b.db", "cl-b.db-wal", "cl-b.db-shm", "cl-e.db", "cl-e.db-wal", "cl-e.db-shm", "cl-g.db" };
	for (int i = 0; i < 10; i++) unlink(n[i]);
}
static void apple_calls(void) {
	int (*key)(sqlite3 *, const void *, int) = need("sqlite3_key");
	int (*key2)(sqlite3 *, const char *, const void *, int) = need("sqlite3_key_v2");
	int (*rekey)(sqlite3 *, const void *, int) = need("sqlite3_rekey");
	void (*see)(const char *) = need("sqlite3_activate_see");
	int (*carray)(sqlite3 *) = need("sqlite3_carray_init");
	int (*clone)(sqlite3 *, const char *, const char *, int) = need("_sqlite3_db_clone");
	int (*copy)(const char *, sqlite3 *, const char *) = need("_sqlite3_db_copy");
	int (*load)(sqlite3 *, const char *) = need("_sqlite3_maintain_load_factor");
	int (*lockstate)(const char *, int) = need("_sqlite3_lockstate");
	void (*purge)(void) = need("_sqlite3_purgeEligiblePagerCacheMemory");
	sqlite3 *db, *d2;
	gone();
	sqlite3_open("cl-a.db", &db);
	see("x"); purge();
	printf("key %d %d rekey %d errcode %d\n", key(db, "abc", 3), key2(db, "main", "abc", 3), rekey(db, "abc", 3), sqlite3_errcode(db));
	printf("carray %d\n", carray(db));
	show(db, "pragma journal_mode=wal");
	show(db, "pragma synchronous");
	show(db, "create table t(a)");
	show(db, "pragma synchronous");
	sqlite3_exec(db, "with recursive n(i) as (select 1 union all select i+1 from n where i<3000) insert into t select printf('%0400d', i) from n", 0, 0, 0);
	sqlite3_open("cl-a.db", &d2);
	show(d2, "pragma synchronous");
	show(d2, "select count(*) from t");
	show(d2, "pragma synchronous");
	sqlite3_close(d2);
	int rc = clone(db, NULL, "cl-b.db", 0);
	printf("clone %d %s\n", rc, sqlite3_errmsg(db));
	copy_state("cl-b.db");
	printf("clone again %d\n", clone(db, "main", "cl-b.db", 0));
	printf("clone bad %d %d\n", clone(db, "nosuch", "cl-e.db", 0), clone(db, NULL, NULL, 0));
	printf("copy %d\n", copy("cl-e.db", db, NULL));
	copy_state("cl-e.db");
	printf("copy onto existing %d\n", copy("cl-e.db", db, "main"));
	FILE *g = fopen("cl-g.db", "w"); for (int i = 0; i < 8192; i++) fputc('G', g); fclose(g);
	rc = copy("cl-g.db", db, NULL);
	printf("copy onto garbage %d\n", rc);
	copy_state("cl-g.db");
	printf("lockstate idle %d\n", lockstate("cl-a.db", getpid()));
	int fds[2], out[2]; char c;
	pipe(fds); pipe(out);
	pid_t pid = fork();
	if (pid == 0) {
		sqlite3_open("cl-b.db", &d2);
		sqlite3_exec(d2, "pragma journal_mode=delete; begin exclusive", 0, 0, 0);
		write(out[1], "x", 1);
		read(fds[0], &c, 1);
		_exit(0);
	}
	read(out[0], &c, 1);
	printf("lockstate locked %d other %d missing %d\n", lockstate("cl-b.db", pid), lockstate("cl-b.db", 1), lockstate("/nonexistent/x", pid));
	write(fds[1], "x", 1);
	waitpid(pid, 0, 0);
	sqlite3_exec(db, "delete from t where rowid % 2 = 0", 0, 0, 0);
	show(db, "pragma page_count");
	printf("load %d\n", load(db, NULL));
	show(db, "pragma auto_vacuum");
	show(db, "pragma page_count");
	sqlite3_exec(db, "delete from t where rowid > 10", 0, 0, 0);
	show(db, "pragma page_count");
	sqlite3_close(db);
	gone();
}
int main(void) {
	int (*truncate_db)(sqlite3 *, const char *) = need("_sqlite3_db_truncate");
	int (*copy_compact)(const char *, sqlite3 *, const char *) = need("_sqlite3_db_copy_compact");
	int (*check)(const char *) = need("_sqlite3_integrity_check");
	void *(*busy)(void) = need("_sqlite3_system_busy_handler");
	int (*bind_blob_b)(sqlite3_stmt *, int, const void *, int, void (^)(const void *)) = need("sqlite3_bind_blob_b");
	int (*bind_text_b)(sqlite3_stmt *, int, const char *, int, void (^)(const void *)) = need("sqlite3_bind_text_b");
	int (*exec_b)(sqlite3 *, const char *, int (^)(sqlite3_stmt *)) = need("sqlite3_exec_b");
	int (*ia_create)(sqlite3 *, const char *, void **) = need("sqlite3_intarray_create");
	int (*ia_bind)(void *, int, sqlite3_int64 *, void (*)(void *)) = need("sqlite3_intarray_bind");
	sqlite3 *db;
	unlink("cl-p.db"); unlink("cl-c.db");
	sqlite3_open("cl-p.db", &db);
	sqlite3_exec(db, "pragma journal_mode=wal; create table t(a, b); insert into t values(1,'x'),(2,'y'),(3,'z')", 0, 0, 0);
	__block int rows = 0, freed = 0;
	int rc = exec_b(db, "select a from t; select b from t", ^int(sqlite3_stmt *s) { printf("row %s\n", sqlite3_column_text(s, 0)); rows++; return 0; });
	printf("exec_b %d rows %d\n", rc, rows);
	rc = exec_b(db, "select a from t", ^int(sqlite3_stmt *s) { (void)s; return 1; });
	printf("abort %d %s\n", rc, sqlite3_errmsg(db));
	printf("error %d\n", exec_b(db, "select * from nosuch", NULL));
	sqlite3_stmt *st;
	sqlite3_prepare_v2(db, "select ?1, length(?2)", -1, &st, 0);
	printf("bind %d %d\n", bind_text_b(st, 1, "hello", -1, ^(const void *p) { freed++; (void)p; }), bind_blob_b(st, 2, "abcd", 4, ^(const void *p) { freed++; (void)p; }));
	sqlite3_step(st); printf("%s %d\n", sqlite3_column_text(st, 0), sqlite3_column_int(st, 1));
	sqlite3_finalize(st);
	printf("freed %d\n", freed);
	void *ia = NULL; static sqlite3_int64 v[] = { 1, 3, 9 };
	printf("intarray %d %d\n", ia_create(db, "nums", &ia), ia_bind(ia, 3, v, NULL));
	show(db, "select a, b from t where a in nums");
	printf("compact %d\n", copy_compact("cl-c.db", db, NULL));
	copy_state("cl-c.db");
	printf("bad name %d %s\n", copy_compact("cl-d.db", db, "nosuch"), sqlite3_errmsg(db));
	printf("check %d %d\n", check("cl-p.db"), check("/dev/null/x"));
	FILE *f = fopen("cl-bad.db", "w"); for (int i = 0; i < 4096; i++) fputc('A', f); fclose(f);
	printf("check bad %d\n", check("cl-bad.db"));
	printf("busy %d\n", busy() != NULL);
	rc = truncate_db(db, NULL);
	printf("truncate %d\n", rc);
	show(db, "select count(*) from sqlite_master");
	show(db, "pragma journal_mode");
	sqlite3_close(db);
	apple_calls();
	unlink("cl-p.db"); unlink("cl-c.db"); unlink("cl-bad.db"); unlink("cl-d.db");
	return 0;
}
