#pragma comment(option, "-Wwrite-strings -Werror=discarded-qualifiers")
void func()
{
    char *ccp = "123";
    fink();
}
__attribute__((stuff)) int fink() {return 0;}
int main() {return 0;}
