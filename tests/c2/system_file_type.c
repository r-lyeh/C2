// <mntent.h> includes glibc's own FILE header: C²'s FILE stays the one (either include order)
#include <mntent.h>
#include <stdio.h>
int main(void){ FILE *f = setmntent("/proc/mounts", "r"); printf("%d\n", f != 0); if (f) endmntent(f); return 0; }
