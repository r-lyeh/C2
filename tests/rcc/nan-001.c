int printf(const char *, ...);
__attribute__((noinline)) void t1(double a, double b, double c, double d) {
	printf("%g %g %g %g\n", a, b, c, d);
}
__attribute__((noinline)) void t2(float a, float b, float c, float d) {
	printf("%g %g %g %g\n", a, b, c, d);
}
int main() {
	t1(	-__builtin_nan(""), __builtin_nan(""),
		-__builtin_nans(""), __builtin_nans(""));
	t1(-__builtin_nan("0xffffffffffffffff"), __builtin_nan("0xffffffffffffffff"),
		-__builtin_nans("0xffffffffffffffff"), __builtin_nans("0xffffffffffffffff"));
	t1(	-__builtin_nan("0x1"), __builtin_nan("0x2"),
		-__builtin_nans("0x3"), __builtin_nans("0x4"));
	t2(	-__builtin_nanf(""), __builtin_nanf(""),
		-__builtin_nansf(""), __builtin_nansf(""));
	t2( -__builtin_nanf("0xffffffff"), __builtin_nanf("0xffffffff"),
		-__builtin_nansf("0xffffffff"), __builtin_nansf("0xffffffff"));
	t2( -__builtin_nanf("0x1"), __builtin_nanf("0x2"),
		-__builtin_nansf("0x3"), __builtin_nansf("0x4"));
	return 0;
}
