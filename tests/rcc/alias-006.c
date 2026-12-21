int x(const char *, ...) __asm__("printf");
int main() {
	x("OK\n");
	return 0;
}
