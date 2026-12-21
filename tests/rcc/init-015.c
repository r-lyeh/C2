typedef struct {int x; struct {int y;}; int z;} t;
t a = {1, 2, 3};
t b = {.x = 1, {.y = 2}, .z = 3};
t c = {.x = 1, .y = 2, .z = 3};
t d = {.x = 1, 2, 3};
t e = {.y = 2, 3, 4};
//t f = {{.y = 2}};
