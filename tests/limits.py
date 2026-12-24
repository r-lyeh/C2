#!/usr/bin/env python3
"""Programs with a lot of one thing: the compiler's tables grow, none may stop at a size or forget what comes after it.

    python tests/limits.py [path/to/c2]         (tests/test.py runs it with the c2 tests)
"""
import os, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))


def programs():                                        # (name, {file: text}, the main file, what it prints)
    def each(n, f, sep='\n'): return sep.join(f(i) for i in range(n)) + '\n'
    yield 'modules', dict([('x%d.c2' % i, '#import "reg"\nstatic int here = add(%d);\nint helper() { return here; }\n[[export]] int get%d() { return helper(); }\n' % (i, i))
                           for i in range(700)] + [('reg.c2', 'int n, sum;\n[[export]] int add(int v) { n++; sum += v; return n; }\n[[export]] int total() { return sum; }\n'),
                           ('m.c2', each(700, lambda i: '#import "x%d"' % i) + '#import "reg"\nint main() { printf("%d %d\\n", reg.total(), x699.get699()); }\n')]), 'm.c2', '244650 700'
    yield 'headers', dict([('h%d.h' % i, '#pragma once\ntypedef struct { int a; } T%d;\nstatic int g%d(void) { return %d; }\n' % (i, i, i)) for i in range(1500)] +
                          [('m.c', '#include <stdio.h>\n' + each(1500, lambda i: '#include "h%d.h"' % i) * 2 + 'int main(void) { printf("%d\\n", g1499()); }\n')]), 'm.c', '1499'
    yield 'addresses', {'m.c': '#include <stdio.h>\nvoid set(int *p, int v) { *p = v; }\nint main(void) {\n' + each(700, lambda i: 'int a_variable_with_a_name_of_more_than_31_characters_%d = 0;' % i) +
                        each(700, lambda i: 'set(&a_variable_with_a_name_of_more_than_31_characters_%d, %d);' % (i, i)) + 'long t = 0;\n' +
                        each(700, lambda i: 't += a_variable_with_a_name_of_more_than_31_characters_%d;' % i) + 'printf("%ld\\n", t); }\n'}, 'm.c', '244650'
    yield 'enums', {'m.c2': each(1500, lambda i: 'enum E%d { A%d, B%d = %d };' % (i, i, i, i + 1)) + 'int main() { E1499 e = B1499; puts(e.name()); }\n'}, 'm.c2', 'B1499'
    yield 'overloads and owning structs', {'m.c2': each(300, lambda i: 'struct S%d { string s; };\nvoid show(S%d *p) { printf("%%s ", p->s); }' % (i, i)) +
                        'int main() { S299 a; a.s = f"x{1}"; S299 b = a; show(&b); S0 c; c.s = f"y"; show(&c); puts(""); }\n'}, 'm.c2', 'x1 y'
    yield 'operators', {'m.c2': each(700, lambda i: 'struct O%d { int a; };\n[[operator+]] O%d plus(O%d x, O%d y) { return (O%d){x.a + y.a}; }' % (i, i, i, i, i)) +
                        'int main() { O699 a = {3}, b = {4}; printf("%d\\n", (a + b).a); }\n'}, 'm.c2', '7'
    yield 'overloaded names', {'m.c2': each(500, lambda i: 'int f%d(int a) { return a + %d; }\nint f%d(const char *a) { return -1; }' % (i, i, i)) +
                        'int main() { printf("%d %d\\n", f499(1), f499("")); }\n'}, 'm.c2', '500 -1'
    yield 'labels, defers, strings', {'m.c2': 'int main() { int t = 0;\n' + each(900, lambda i: 'l%d: t++; if (t == -%d) goto l%d;' % (i, i + 1, i)) + each(300, lambda i: 'defer t++;') +
                        each(300, lambda i: 'string z%d = f"{t}";' % i) + 'printf("%d %s\\n", t, z299); }\n'}, 'm.c2', '900 900'
    yield 'nested functions', {'m.c2': 'int main() { int t = 0;\n' + each(200, lambda i: 'int fn%d(int a) { return a + %d; }' % (i, i)) + each(200, lambda i: 't += fn%d(1);' % i) + 'printf("%d\\n", t); }\n'}, 'm.c2', '20100'
    yield 'reflected types', {'m.c2': each(2500, lambda i: 'struct R%d { int a%d; };' % (i, i)) + 'int main() { int n = 0;\n' + each(2500, lambda i: 'n += reflect(R%d)->size;' % i) + 'printf("%d\\n", n); }\n'}, 'm.c2', '10000'
    yield 'key types', {'m.c2': each(400, lambda i: 'struct K%d { int a; };\nint k%d() { map(K%d, int) m; K%d k = {%d}; m[k] = 1; return m[k]; }' % (i, i, i, i, i)) +
                        'int main() { int n = 0;\n' + each(400, lambda i: 'n += k%d();' % i) + 'printf("%d\\n", n); }\n'}, 'm.c2', '400'
    yield 'static locals', {'m.c2': 'int one() { return 1; }\nint main() { int n = 0;\n' + each(700, lambda i: 'static int s%d = one() + %d; n += s%d;' % (i, i, i)) + 'printf("%d\\n", n); }\n'}, 'm.c2', '245350'
    yield 'conditions', {'m.c': '#include <stdio.h>\n' + '#if 1\n' * 400 + 'int x = 5;\n' + '#endif\n' * 400 + '#pragma pack(push, 1)\n' * 100 + '#pragma pack(pop)\n' * 100 +
                         'int main(void) { printf("%d\\n", x); }\n'}, 'm.c', '5'
    yield 'arguments', {'m.c2': 'int main() { printf("' + '%d ' * 100 + '\\n", ' + ', '.join(map(str, range(100))) + '); }\n'}, 'm.c2', ' '.join(map(str, range(100)))
    yield 'main()s', dict([('p%d.c2' % i, 'int main() { static int n; n++; }\n') for i in range(100)] + [('m.c2', each(100, lambda i: '#import "p%d"' % i) + 'int main() { puts("last"); }\n')]), 'm.c2', 'last'


def run(c2):
    for name, files, main, want in programs():
        with tempfile.TemporaryDirectory() as d:
            for f, text in files.items():
                with open(os.path.join(d, f), 'w', encoding='utf-8', newline='\n') as o: o.write(text)
            try: r = subprocess.run([os.path.abspath(c2), main], cwd=d, capture_output=True, text=True, timeout=120, stdin=subprocess.DEVNULL)
            except subprocess.TimeoutExpired: yield name, False, 'more than 120 s'; continue
            got = r.stdout.strip()
            yield name, got == want and r.returncode == 0, '%s, not %s' % (((r.stderr.strip().split('\n') + [''])[0] or repr(got))[:200], want)


if __name__ == '__main__':
    bad = 0
    for name, ok, why in run(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'c2.exe' if os.name == 'nt' else 'c2')):
        print('%-32s %s' % (name, 'ok' if ok else 'FAIL: ' + why)); bad += not ok
    sys.exit(bad != 0)
