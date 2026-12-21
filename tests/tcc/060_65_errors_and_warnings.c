#pragma comment(option, "-Wunsupported -Werror -Wno-error=implicit-function-declaration")
void func()
{
    char *ccp = "123";
    fink();
}
__attribute__((stuff)) int fink() {return 0;}
int main() {return 0;}
