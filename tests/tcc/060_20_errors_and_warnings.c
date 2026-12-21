void f(char*);
void g(void) {
  f((char[]){1, ,});
}
