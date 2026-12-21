int printf(const char *, ...);

int foo(int *n)
{
	printf("foo(%d)\n", *n);
	return 1;
}

int x __attribute__((cleanup(foo))) = 1;

int main()
{
	int y __attribute__((cleanup(foo))) = 2;
	int __attribute__((cleanup(foo))) static a = 3;
	int __attribute__((cleanup(foo))) auto b = 4;
	return 0;
}
