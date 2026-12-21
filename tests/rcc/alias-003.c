int printf(const char *, ...);
int x = 42;
int y __attribute__((alias("x")));
int z __asm__("x");
int main() {
	printf("%d\n", x);
	printf("%d\n", y);
	printf("%d\n", z);
	return 0;
}
