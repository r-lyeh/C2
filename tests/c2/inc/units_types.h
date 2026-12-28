typedef struct db db;
struct node;
int db_close(db*);
db *db_open(void);
int db_first(db *, struct node *);
void db_each(int (*f)(db *));
extern struct pt { int x, y; } origin;
struct pt mid(struct pt a);
