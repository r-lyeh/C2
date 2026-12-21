int puts(const char *);
int x(const char *, ...) __asm__("printf");
int x(const char * f, ...) {
	return puts("OK\n");
}
int main() {
	x("FAIL\n");
	return 0;
}
