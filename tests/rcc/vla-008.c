int main() {
	int n = 5;
	int (*p)[n];
	return sizeof(*p);
}
