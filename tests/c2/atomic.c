// _Atomic and <stdatomic.h>: loads, stores, ++/--, compound assignment (one fetch_op, or a
// compare-exchange loop: *=, <<=, floats), pointers stepping by elements, compare-exchange, flags
// shape: main calls __c2_atomic at least 20 times
#include <stdatomic.h>
#include <stdio.h>

_Atomic int a;
atomic_long counter = 5;
_Atomic(double) d = 1.5;
_Atomic float f;
int arr[4];
int *_Atomic ap;
atomic_flag fl = ATOMIC_FLAG_INIT;
struct S { atomic_int n; int x; } s;

int main(void) {
    a++; ++a; a += 10; a -= 3; a *= 3; a <<= 1; a |= 1;
    int old = a++;
    printf("%d %d\n", old, a);
    counter += 2; counter--;
    long was = atomic_fetch_add(&counter, 10);
    printf("%ld %ld\n", was, atomic_load(&counter));
    d += 0.25; d *= 2; f = 1.0f; f -= 0.5f;
    printf("%g %g\n", d, (double)f);
    ap = arr; ap++; ap += 2;
    int *q = atomic_fetch_sub(&ap, 1);
    int at = (int)(ap - arr);
    printf("%d %d %d\n", (int)(q - arr), at, (int)(--ap - arr));
    int e = 0;
    int ok = atomic_compare_exchange_strong(&s.n, &e, 7);
    printf("%d %d\n", ok, e);
    ok = atomic_compare_exchange_weak_explicit(&s.n, &e, 9, memory_order_acq_rel, memory_order_relaxed);
    printf("%d %d %d\n", ok, e, atomic_load(&s.n));
    ok = atomic_compare_exchange_strong(&s.n, &e, 9);
    printf("%d %d %d\n", ok, e, s.n);
    int t1 = atomic_flag_test_and_set(&fl), t2 = atomic_flag_test_and_set(&fl);
    atomic_flag_clear(&fl);
    printf("%d %d %d\n", t1, t2, atomic_flag_test_and_set(&fl));
    atomic_store(&a, -1);
    int x = atomic_exchange(&a, 3);
    printf("%d %d\n", x, a);
    atomic_uchar uc = 250; uc += 10;
    _Atomic short sh = -2; sh--;
    atomic_uint bits = 0xf0; atomic_fetch_and(&bits, 0x3c); atomic_fetch_or(&bits, 1); atomic_fetch_xor(&bits, 0x11); bits ^= 2;
    printf("%d %d %#x\n", uc, sh, bits);
    printf("%d %d\n", (int)sizeof(atomic_int), atomic_is_lock_free(&counter));
    atomic_thread_fence(memory_order_seq_cst);
    _Atomic(_Bool) flag = 0; flag = 5;
    printf("%d %d\n", flag, _Generic(a, int: 1, default: 0));
    return 0;
}
