typedef enum {x1,x2,x3} t1;
typedef enum {y1,y2,y3} t2;
typedef void (*f)(t1);
typedef void (*f)(const t1);
typedef void (*f)(t2);
