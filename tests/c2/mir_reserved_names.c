// variables and parameters MIR reserves (fp, hr<digits>): C² renames them in MIR
#include <stdio.h>
int twice(int hr1) { return hr1 * 2; }
int main(void) {
    int hr = 1, fp = 2, hr2 = 3;
    printf("%d %d %d %d\n", hr, fp, hr2, twice(hr2));
    return hr - 1;
}
