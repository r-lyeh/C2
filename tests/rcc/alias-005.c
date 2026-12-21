int printf(const char *, ...);
int x(const char *, ...) __attribute__((alias("printf")));
int main() {
	x("FAIL\n");
	return 1;
}
