typedef union {int x;} t;
void test(int n) {
	((t)n);
}
