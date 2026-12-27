// <pthread.h> with _GNU_SOURCE uses clockid_t, which it expects from <time.h>: c2's own had none
#include <stdio.h>
#define _GNU_SOURCE
#ifdef __linux__
#include <pthread.h>
#include <sys/types.h>
#include <time.h>
clockid_t id = 1;
#else
#include <time.h>
int id = 1;
#endif
int main(void) { printf("%d\n", (int)id); return 0; }
