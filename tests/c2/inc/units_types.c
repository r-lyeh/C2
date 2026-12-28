/* its own `db`, `node` and `pt`, as units_types.h has them (sqlite3.c and sqlite3.h): one type to the linker */
#include <stdio.h>
typedef struct db db;
int db_close(db*);
db *db_open(void);
struct node { int a, b; };
int db_first(db *, struct node *);
void db_each(int (*f)(db *));
struct pt { int x, y; };
struct pt mid(struct pt a);
struct db { int n; struct node *first; };
static db one = {3};
db *current = &one;
struct pt origin = {4, 6};
struct pt mid(struct pt a) { a.x /= 2, a.y /= 2; return a; }
db *db_open(void) { return &one; }
int db_first(db *d, struct node *n) { return d->n + n->a + mid(origin).y; }
void db_each(int (*f)(db *)) { printf("each %d\n", f(db_open()) + db_open()->n); }
int db_close(db *d) { return d->n; }
