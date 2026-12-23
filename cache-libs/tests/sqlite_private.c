/* Apple's private sqlite3 calls, looked up at run time (the SDK's stub does not list them all). */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>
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
	unlink("cl-p.db"); unlink("cl-c.db"); unlink("cl-bad.db"); unlink("cl-d.db");
	return 0;
}
