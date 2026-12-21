typedef union {int x; double y;} t;
t a = {1};
t b = {2.4};
t c = {.x=1};
t d = {.y=2.4};
t e = {.x=1, .y=2.4};
t f = {1, 2.4};
t g = {1, 2.4, 0};
