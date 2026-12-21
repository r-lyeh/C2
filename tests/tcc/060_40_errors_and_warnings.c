int main () {
    int hello(int);
    hello(123);
    return 0;
}
int printf(const char*, ...);
static int hello(int a)
{ printf("%s: a = %d\n", __FUNCTION__, a); return 0; }
