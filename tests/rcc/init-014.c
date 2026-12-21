int a[5] = {[4]=4, [0]=0, 1, 2, 3, 4};
typedef struct {int x, y;} t;
t b = {.x = 1, 2};
t c = {1, .x = 2, 3};
t d = {.y = 2, 3};
