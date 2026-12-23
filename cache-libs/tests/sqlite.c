#include <stdio.h>
#include <sqlite3.h>
#include <unistd.h>
static int row(void *u, int n, char **v, char **c) {
	(void)u;
	for (int i = 0; i < n; i++) printf("%s=%s ", c[i], v[i] ? v[i] : "NULL");
	printf("\n");
	return 0;
}
static void run(sqlite3 *db, const char *sql) {
	char *e = NULL;
	int r = sqlite3_exec(db, sql, row, NULL, &e);
	if (r) printf("error %d %s\n", r, e);
	sqlite3_free(e);
}
int main(void) {
	sqlite3 *db;
	printf("version %s %d threadsafe %d\n", sqlite3_libversion(), sqlite3_libversion_number(), sqlite3_threadsafe());
	unlink("cl-s.db");
	sqlite3_open("cl-s.db", &db);
	run(db, "pragma journal_mode=wal; pragma page_size; pragma synchronous; pragma cache_size; pragma foreign_keys; pragma recursive_triggers; pragma fullfsync; pragma checkpoint_fullfsync; pragma journal_size_limit; pragma temp_store; pragma auto_vacuum; pragma secure_delete; pragma legacy_alter_table; pragma trusted_schema; pragma automatic_index;");
	run(db, "create table t(a integer primary key, b text, c real); with recursive n(i) as (select 1 union all select i+1 from n where i<500) insert into t select i, printf('row %d', i), i/7.0 from n;");
	run(db, "select count(*), sum(c), group_concat(substr(b,5),',') from t where a<12;");
	run(db, "select round(sqrt(2),10), floor(-1.5), json_extract('{\"a\":[1,2,3]}','$.a[2]'), upper('abc'), hex(zeroblob(4)), typeof(1.0), datetime(0,'unixepoch');");
	run(db, "create virtual table f using fts5(x); insert into f values('the quick brown fox'),('lazy dog'); select highlight(f,0,'[',']') from f where f match 'quick OR dog' order by rank;");
	run(db, "create virtual table f3 using fts4(x); insert into f3 values('alpha beta'); select snippet(f3) from f3 where f3 match 'beta';");
	run(db, "create virtual table r using rtree(id,x0,x1); insert into r values(1,0,5),(2,6,9); select id from r where x0<=7 and x1>=7;");
	run(db, "explain query plan select * from t where a=5;");
	run(db, "select * from nosuch; insert into t(a) values(1); select \"dq string\";");
	sqlite3_stmt *s;
	sqlite3_prepare_v2(db, "select ?1, :n, a, b from t where a=?1", -1, &s, NULL);
	sqlite3_bind_int(s, 1, 3); sqlite3_bind_text(s, 2, "x", -1, SQLITE_STATIC);
	while (sqlite3_step(s) == SQLITE_ROW) printf("%d %s %s %s table %s column %s\n", sqlite3_column_int(s, 0), sqlite3_column_text(s, 1), sqlite3_column_text(s, 2), sqlite3_column_text(s, 3), sqlite3_column_table_name(s, 3), sqlite3_column_origin_name(s, 3));
	sqlite3_finalize(s);
	run(db, "pragma integrity_check;");
	sqlite3_close(db);
	unlink("cl-s.db");
	return 0;
}
