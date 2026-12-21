int main() {
	int n = 5;
	extern int a[n];
	return sizeof(a);
}
