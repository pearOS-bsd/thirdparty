#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <histedit.h>
#include <readline/readline.h>
#include <readline/history.h>
int main(void) {
	History *h = history_init(); HistEvent ev;
	history(h, &ev, H_SETSIZE, 100);
	history(h, &ev, H_ENTER, "first line"); history(h, &ev, H_ENTER, "second line"); history(h, &ev, H_ADD, " more");
	history(h, &ev, H_GETSIZE); printf("size %d\n", ev.num);
	for (int r = history(h, &ev, H_LAST); r >= 0; r = history(h, &ev, H_PREV)) printf("%d %s\n", ev.num, ev.str);
	history(h, &ev, H_SAVE, "cl-hist");
	FILE *f = fopen("cl-hist", "r"); for (int c; (c = fgetc(f)) != EOF;) putchar(c); fclose(f); unlink("cl-hist");
	history_end(h);
	Tokenizer *t = tok_init(NULL); int argc; const char **argv;
	printf("tok %d\n", tok_str(t, "a \"b c\" d\\ e 'f'\n", &argc, &argv));
	for (int i = 0; i < argc; i++) printf("[%s]\n", argv[i]);
	tok_end(t);
	using_history(); add_history("one"); add_history("two words"); add_history("three");
	printf("len %d base %d\n", history_length, history_base);
	char *o = NULL; printf("expand %d ", history_expand("!two", &o)); printf("%s\n", o);
	printf("search %d\n", history_search_prefix("two", -1));
	rl_instream = fopen("/dev/null", "r");
	printf("readline %s\n", rl_readline_name ? rl_readline_name : "(null)");
	return 0;
}
