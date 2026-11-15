/* a parameter named x, then a typedef x at file scope: the parameter is gone by then */
double g(double x) { return x; }
typedef int x;
x a = 3;
int main(void) { x b = a; return b - 3; }
