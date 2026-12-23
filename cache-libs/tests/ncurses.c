#include <stdio.h>
#include <stdlib.h>
#include <curses.h>
#include <term.h>
#include <panel.h>
#include <menu.h>
#include <form.h>
static void show(const char *s) { if (s == NULL) { printf("NULL"); return; } if (s == (char *)-1) { printf("-1"); return; } for (; *s; s++) printf("%02x", (unsigned char)*s); }
int main(void) {
	setenv("LINES", "24", 1); setenv("COLUMNS", "80", 1);
	printf("version %s\n", curses_version());
	const char *terms[] = { "xterm-256color", "vt100", "ansi", "screen" };
	const char *caps[] = { "cup", "clear", "setaf", "smso", "kcuu1", "el", "nosuch" };
	int err;
	for (int i = 0; i < 4; i++) {
		if (setupterm((char *)terms[i], 1, &err) != OK) { printf("no %s\n", terms[i]); continue; }
		printf("%s colors %d cols %d am %d", terms[i], tigetnum("colors"), tigetnum("cols"), tigetflag("am"));
		for (int c = 0; c < 7; c++) { printf(" %s:", caps[c]); show(tigetstr((char *)caps[c])); }
		printf(" goto:"); show(tparm(tigetstr("cup"), 3, 7, 0, 0, 0, 0, 0, 0, 0)); printf("\n");
	}
	FILE *out = tmpfile(), *in = fopen("/dev/null", "r");
	SCREEN *sc = newterm("xterm-256color", out, in);
	set_term(sc);
	start_color(); init_pair(1, COLOR_RED, COLOR_BLUE);
	WINDOW *w = newwin(10, 30, 2, 3);
	box(w, 0, 0); wattron(w, COLOR_PAIR(1) | A_BOLD); mvwprintw(w, 2, 2, "hello %d", 42); wattroff(w, COLOR_PAIR(1) | A_BOLD);
	PANEL *p = new_panel(w); update_panels();
	ITEM *it[] = { new_item("one", "first"), new_item("two", "second"), NULL };
	MENU *m = new_menu(it); set_menu_win(m, w); set_menu_sub(m, derwin(w, 3, 20, 4, 2)); post_menu(m); menu_driver(m, REQ_DOWN_ITEM);
	FIELD *fl[] = { new_field(1, 10, 0, 0, 0, 0), NULL };
	FORM *fm = new_form(fl); set_form_win(fm, w); set_form_sub(fm, derwin(w, 1, 12, 8, 2)); post_form(fm);
	form_driver(fm, 'h'); form_driver(fm, 'i'); form_driver(fm, REQ_VALIDATION);
	update_panels(); doupdate();
	printf("item %s field [%.3s] %d %d\n", item_name(current_item(m)), field_buffer(fl[0], 0), COLORS, COLOR_PAIRS);
	for (int y = 0; y < 10; y++) { for (int x = 0; x < 30; x++) printf("%lx,", (unsigned long)mvwinch(w, y, x)); printf("\n"); }
	del_panel(p); endwin();
	long n = ftell(out); rewind(out);
	printf("output %ld ", n); for (int c; (c = fgetc(out)) != EOF;) printf("%02x", c); printf("\n");
	return 0;
}
