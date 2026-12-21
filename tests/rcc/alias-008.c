int printf(const char *, ...);
int x __asm__("y") = 42;
int main() {
	printf("%d\n", x);
	return 0;
}
