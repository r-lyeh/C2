int main() {
	int n = 5;
	static int (*p)[n];
	return sizeof(*p);
}
