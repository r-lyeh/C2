struct A;
void f(struct A *);

int main()
{
    f(&(struct A){});
}

struct A {
    int x;
};
