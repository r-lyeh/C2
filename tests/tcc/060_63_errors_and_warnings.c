#pragma comment(option, "-Wunsupported -Wno-implicit-function-declaration -Wstuff")
void func()
{
    char *ccp = "123";
    fink();
}
__attribute__((stuff)) int fink() {return 0;}
int main() {return 0;}
