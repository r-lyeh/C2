/* another one, with a static helper of the same name, and a struct of its own named like several_files.c2's */
struct Hero { const char *who; };
static int helper(int v) { return v + 1000; }
static struct Hero hero = {"b"};
int plus_thousand(int v) { return helper(v); }
const char *b_name(void) { return hero.who; }
