#!/usr/bin/env python3
"""Random recursive functions, C² against the C compiler: accumulators (+ * & | ^), early ways out, two calls, loads,
   parameters it changes, void ones.   python3 tests/fuzz_recursion.py [-n 200] [--seed 1] [--cc gcc] [--c2 ./c2]"""
import argparse, os, random, subprocess, sys, tempfile
ap = argparse.ArgumentParser()
ap.add_argument('-n', type=int, default=100); ap.add_argument('--seed', type=int, default=1)
ap.add_argument('--cc', default='gcc'); ap.add_argument('--c2', default=os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'c2'))
a = ap.parse_args()
OPS = ['+', '*', '&', '|', '^', '-']

# (memory is read in statements of its own: in `g + f(n)`, whether g is read before the call is the compiler's choice)
def pure(r): return r.choice(['n', 'k', '1', '3', '-2', 'n + k', 'n * 3', 'k ^ n', '(n & 1)', '7u', '(char)k'])
def leaf(r): return r.choice(['n', 'k', '1', '3', '-2', 'n + k', 'n * 3', 'tab[n & 7]', 'k ^ n', '(n & 1)', 'g', '7u', '(char)k'])
def cond(r): return r.choice(['n < 1', 'n <= 0', '!n || n < 0', 'n < 2', '0 >= n', 'n < 1 || k > 500', 'n < 1 || tab[k & 7] == 3'])
def call(r, f): return '%s(%s, %s)' % (f, r.choice(['n - 1', 'n - 2', 'n / 2', '(n - 1) / 2', 'n - 3']), r.choice(['k', 'k + 1', 'k ^ n', 'n']))
def func(r, i, ty):
    f, op = 'f%d' % i, r.choice(OPS)
    s = ['%s %s(int n, %s k) {' % (ty, f, r.choice(['int', 'long long', 'unsigned', 'short']))]
    if r.random() < .15: s.append('    k++;')
    s.append('    if (%s) return %s;' % (cond(r), leaf(r)))
    if r.random() < .3: s.append('    if (%s) return %s;' % (r.choice(['n & 1', 'k & 4', 'n == 5']), r.choice([leaf(r), '%s %s %s' % (call(r, f), op, pure(r)), call(r, f)])))
    if r.random() < .3: s.append('    %s' % r.choice(['g += n;', 'g ^= k;', 'tab[n & 7] += 1;', 'k += n;', 'n--;']))
    parts = [call(r, f)] + ([call(r, f)] if r.random() < .5 else []) + [pure(r) for _ in range(r.randint(0, 2))]
    r.shuffle(parts)
    ops = [op if r.random() < .85 else r.choice(OPS) for _ in parts[1:]]
    if r.random() < .25 and len(parts) > 1:
        s.append('    %s t = %s;' % (ty, parts[0] if parts[0].startswith('f') else leaf(r))); parts[0] = 't'
    e = parts[0]
    for o, p in zip(ops, parts[1:]): e = '%s %s %s' % (e if r.random() < .5 else '(' + e + ')', o, p)
    return '\n'.join(s + ['    return %s;' % e, '}'])
def program(seed):
    r = random.Random(seed); n = 4
    tys = [r.choice(['int', 'long long', 'unsigned', 'unsigned long long', 'short', 'unsigned char']) for _ in range(n)]
    s = ['#include <stdio.h>', 'static int g, tab[8] = {5, 3, -1, 8, 2, 7, 0, 9};'] + [func(r, i, t) for i, t in enumerate(tys)]
    s += ['static void v(int n, int *p) { if (n <= 0) return; v(n - 1, p); *p = *p * 3 + n; v(n - 2, p); }', 'int main(void) {', '    int c = 1; v(9, &c); printf("%d\\n", c);']
    for i in range(n):
        s.append('    for (int n = -1; n < 14; n++) printf("%%lld ", (long long)f%d(n, %d));' % (i, r.randint(-5, 9)))
        s.append('    printf("| %d\\n", g);')
    return '\n'.join(s + ['    return 0;', '}', ''])
bad = same = 0
with tempfile.TemporaryDirectory() as d:
    src, exe = os.path.join(d, 'r.c'), os.path.join(d, 'r.exe')
    for seed in range(a.seed, a.seed + a.n):
        open(src, 'w').write(program(seed))
        if subprocess.run([a.cc, '-w', '-O1', '-fwrapv', '-fno-strict-aliasing', src, '-o', exe]).returncode: sys.exit('seed %d: %s failed' % (seed, a.cc))
        want = subprocess.run([exe], capture_output=True, timeout=60).stdout.replace(b'\r', b'')
        for args in ([], ['-O1'], ['-g'], ['-i']):
            try: got = subprocess.run([a.c2, *args, src], capture_output=True, timeout=120).stdout.replace(b'\r', b'')
            except subprocess.TimeoutExpired: got = b'timeout'
            if got != want: bad += 1; print('seed %d differs: c2 %s' % (seed, ' '.join(args))); open('fuzz_recursion_%d.c' % seed, 'w').write(program(seed)); break
        else: same += 1
print('%d same, %d differ' % (same, bad)); sys.exit(bad != 0)
