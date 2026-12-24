#!/usr/bin/env python3
"""Random C programs for tests/fuzz.py: generate(seed) gives one's text (msvc: one that means the same to cl).

They are made of what C²'s optimizer and code generators have special cases for: loops that count, fill, copy and
sum; `if`s that update one variable; `/`, `%`, shifts by constants; mixed integer and floating types; structs by
value, nested, in arrays, with bit-fields; small functions to inline, recursion, many parameters, function
pointers, `...`; switch, goto, static and volatile variables; pointers that alias; a counter that goes on
from one run of an inner loop to the next.

No undefined behaviour, by construction: every variable has a value, indexes are masked or bounded by their loop,
divisors aren't 0 or -1, shift counts are in range, a float is clamped before it becomes an integer, a function that
writes globals is called alone in its statement, every loop ends.  Signed overflow wraps (cc -fwrapv, as C² does);
the programs that start with "careful" have none, for `c2 -gg`, which stops at one.

    python tests/fuzzgen.py SEED > prog.c
"""
import random, sys

INTS = ['signed char', 'unsigned char', 'short', 'unsigned short', 'int', 'unsigned', 'long long', 'unsigned long long']
SIZE = dict(zip(INTS, (1, 1, 2, 2, 4, 4, 8, 8)))
FLOATS = ['float', 'double']
UNSIGNED = {'int': 'unsigned', 'unsigned': 'unsigned', 'long long': 'unsigned long long', 'unsigned long long': 'unsigned long long'}
WEIGHTS = (2, 3, 2, 2, 12, 6, 5, 3, 4, 6)
CONSTS = [0, 1, 2, 3, 4, 5, 7, 8, 9, 10, 12, 15, 16, 25, 31, 32, 60, 63, 64, 100, 127, 128, 255, 256, 1000, 1024, 32767, 32768,
          65535, 65536, 1000003, 0x7ffffffe, 0x7fffffff]

HEAD = '''#include <stdio.h>
#include <string.h>
#include <stdarg.h>
static unsigned long long hash = 14695981039346656037ull;
static void mix(unsigned long long v) { hash = (hash ^ v) * 1099511628211ull; }
static unsigned long long bits(double d) { unsigned long long u; if (d != d) return 1; if (d == 0) return 0; memcpy(&u, &d, 8); return u; }
static double lim(double d) { return d > 1e9 ? 1e9 : d < -1e9 ? -1e9 : d == d ? d : 7; }
static double fin(double d) { return d > 1e30 ? 1e30 : d < -1e30 ? -1e30 : d == d ? d : -3; }
'''


def promote(t):
    return 'int' if t in INTS[:4] or t == 'bits' else t


def common(a, b):
    a, b = promote(a), promote(b)
    for t in ('double', 'float', 'unsigned long long', 'long long', 'unsigned'):
        if t in (a, b): return t
    return 'int'


class Var:
    """an lvalue the program can read: its text, type, and whether it may be written here"""
    def __init__(self, text, type, write=True, count=0):
        self.text, self.type, self.write, self.count = text, type, write, count   # (count: an array's length)


class Func:
    def __init__(self, name, ret, params, pure, cost):
        self.name, self.ret, self.params, self.pure, self.cost = name, ret, params, pure, cost


class Gen:
    def __init__(self, seed, msvc=False):
        self.msvc = msvc
        self.r = random.Random(seed)
        self.careful = self.r.random() < .5
        self.out, self.structs, self.globals, self.arrays, self.gstructs, self.sarrays, self.funcs = [], [], [], [], [], [], []
        self.n = 0
        self.scopes = []                               # the scalars in scope: lists of Var
        self.locals_s = []                             # struct variables in scope: (name, struct index, writable)
        self.locals_a = []                             # arrays in scope: Var
        self.loops = []                                # loop variables: (name, its largest value)
        self.pure, self.cost, self.mult, self.depth = False, 0, 1, 0
        self.labels = 0

    def name(self, p):
        self.n += 1
        return '%s%d' % (p, self.n)

    def type(self):
        return self.r.choices(INTS + FLOATS, WEIGHTS)[0]

    def chance(self, p):
        return self.r.random() < p

    # ---- structs
    def make_struct(self):
        r, k = self.r, len(self.structs)
        fields, few = [], r.random() < .4
        same = self.type() if r.random() < .4 else None
        for i in range(r.randint(1, 4 if few else 7)):
            q = r.random()
            if q < .08: fields.append(('m%d' % i, r.choice(['int', 'unsigned']), 'bits', r.randint(1, 31)))
            elif q < .18: fields.append(('m%d' % i, self.type(), 'array', r.choice([2, 3, 4, 8])))
            elif q < .3 and self.structs: fields.append(('m%d' % i, r.randrange(k), 'struct', 0))
            else: fields.append(('m%d' % i, same or self.type(), '', 0))
        self.structs.append(fields)
        t = 'typedef struct {'
        for n, ty, kind, c in fields:
            if kind == 'bits': t += ' %s %s : %d;' % ('signed' if ty == 'int' else ty, n, c)
            elif kind == 'array': t += ' %s %s[%d];' % (ty, n, c)
            elif kind == 'struct': t += ' S%d %s;' % (ty, n)
            else: t += ' %s %s;' % (ty, n)
        self.out.append(t + ' } S%d;' % k)

    def fields(self, s, at, write=True):
        """the scalars in a struct, as Vars"""
        got = []
        for n, ty, kind, c in self.structs[s]:
            p = at + '.' + n
            if kind == 'struct': got += self.fields(ty, p, write)
            elif kind == 'array': got += [Var('%s[%d]' % (p, i), ty, write) for i in range(c)]
            else: got.append(Var(p, 'bits' if kind == 'bits' else ty, write))
        return got

    def struct_init(self, s):
        r, t = self.r, []
        for n, ty, kind, c in self.structs[s]:
            if kind == 'struct': t.append(self.struct_init(ty))
            elif kind == 'array': t.append('{' + ', '.join(self.const(ty) for _ in range(r.randint(1, c))) + '}')
            elif kind == 'bits': t.append(str(r.randrange(2 ** min(c - 1, 15))))
            else: t.append(self.const(ty))
        return '{' + ', '.join(t) + '}'

    # ---- expressions: (text, type), without side effects
    def const(self, t):
        r = self.r
        if t in FLOATS: return r.choice(['0', '1', '-1', '0.5', '2', '-3.25', '100', '1e6', '0.1', '-0.0']) + ('' if t == 'double' else '')
        v = r.choice(CONSTS) if r.random() < .6 else r.randrange(20)
        if t in INTS[:4]: v %= 2 ** (8 * SIZE[t] - 1)
        if r.random() < .3 and not t.startswith('u'): v = -v
        return str(v)

    def literal(self):
        r = self.r
        if r.random() < .12: return r.choice(['0.5', '2.0', '1.0', '-1.5', '1e3', '0.1']), 'double'
        if r.random() < .06: return r.choice(['0.5f', '3.0f', '-0.25f']), 'float'
        v = r.choice(CONSTS) if r.random() < .5 else r.randrange(12)
        q = r.random()
        if q < .12: return '%du' % v, 'unsigned'
        if q < .2: return '%dll' % v, 'long long'
        if q < .24: return '%dull' % (v << r.randrange(33)), 'unsigned long long'
        if q < .4: return '(-%d)' % v, 'int'
        return str(v), 'int'

    def scalars(self, write=False):
        vs = [v for s in self.scopes for v in s] + ([] if self.pure and write else self.globals)
        return [v for v in vs if v.write] if write else vs

    def index(self, count):
        """an index below count"""
        fit = [n for n, most in self.loops if most < count]
        if fit and self.chance(.75): return self.r.choice(fit)
        near = [(n, count - 1 - most) for n, most in self.loops if most < count - 1]
        if near and self.chance(.5):
            n, room = self.r.choice(near)
            return '%s + %d' % (n, self.r.randint(1, min(room, 3)))
        if self.chance(.4): return str(self.r.randrange(count))
        e, t = self.expr(2)
        if t in FLOATS: e = '(int)lim(%s)' % e
        p = 1
        while p * 2 <= count: p *= 2
        return '(unsigned)(%s) %% %d' % (e, count) if self.chance(.3) else '(%s) & %d' % (e, p - 1)

    def place(self, write=False):
        """a variable, an array's item or a struct's field"""
        r, q = self.r, self.r.random()
        arrays = [a for a in self.locals_a + ([] if self.pure and write else self.arrays) if a.write or not write]
        structs = [s for s in self.locals_s if s[2] or not write] + ([] if self.pure and write else self.gstructs)
        sarrays = [] if self.pure and write else self.sarrays
        if self.loops and arrays: q *= .7
        if q < .3 and arrays:
            a = r.choice(arrays)
            return Var('%s[%s]' % (a.text, self.index(a.count)), a.type)
        if .3 <= q < .42 and structs:
            n, s, _ = r.choice(structs)
            return r.choice(self.fields(s, n))
        if .42 <= q < .5 and sarrays:
            n, s, c = r.choice(sarrays)
            return r.choice(self.fields(s, '%s[%s]' % (n, self.index(c))))
        vs = self.scalars(write)
        if write and not vs: return None
        if not vs: return Var(*self.literal())
        return r.choice(vs[-12:]) if r.random() < .8 else r.choice(vs)

    def read(self, v):
        """its value: an unsigned bit-field, an int by C's rules, stays unsigned in MSVC, so for it the program says which"""
        return '(int)' + v.text if self.msvc and v.type == 'bits' else v.text

    def expr(self, d=0):
        r, q = self.r, self.r.random()
        if d >= 4 or q < .12 + d * .14:
            if r.random() < .3: return self.literal()
            if self.loops and r.random() < .25: return r.choice(self.loops)[0], 'int'
            v = self.place()
            return self.read(v), v.type
        if q < .62: return self.binary(d)
        if q < .7:
            a, t = self.expr(d + 1); b, u = self.expr(d + 1)
            return '(%s %s %s)' % (a, r.choice(['<', '<=', '>', '>=', '==', '!=']), b), 'int'
        if q < .76:
            c = self.cond(d + 1); a, t = self.expr(d + 1); b, u = self.expr(d + 1)
            return '(%s ? %s : %s)' % (c, a, b), common(t, u)
        if q < .84:
            a, t = self.expr(d + 1); to = self.type()
            return '(%s)' % self.cast(to, a, t), to
        if q < .89:
            a, t = self.expr(d + 1)
            if t in FLOATS: return '(- %s)' % a, t
            t = promote(t)
            if self.careful: return '(%s)(%s(%s)%s)' % (t, r.choice(['-', '~']), UNSIGNED[t], a), t
            return '(%s%s)' % (r.choice(['- ', '~']), a), t
        if q < .92: return '(!(%s))' % self.cond(d + 1), 'int'
        fs = [f for f in self.funcs if f.pure and f.ret not in range(99) and self.mult * f.cost < 20000]
        if fs and d < 3:
            f = r.choice(fs)
            c = self.call(f, d + 2)
            if c: return c, f.ret
        return self.binary(d)

    def cond(self, d=1):
        r, q = self.r, self.r.random()
        if q < .15 and d < 4: return '%s %s %s' % (self.cond1(d), r.choice(['&&', '||']), self.cond1(d))
        if q < .22: return '!(%s)' % self.cond1(d)
        return self.cond1(d)

    def cond1(self, d):
        r = self.r
        a, t = self.expr(d + 1)
        if r.random() < .15: return a
        b, u = self.expr(d + 2) if r.random() < .5 else self.literal()
        return '(%s %s %s)' % (a, r.choice(['<', '<=', '>', '>=', '==', '!=']), b)

    def binary(self, d):
        r = self.r
        a, t = self.expr(d + 1)
        op = r.choices(['+', '-', '*', '/', '%', '&', '|', '^', '<<', '>>'], (9, 8, 6, 4, 4, 3, 2, 2, 2, 3))[0]
        if op in '/%' and t not in FLOATS:
            if r.random() < .75:
                k = r.choice(CONSTS[2:]) if r.random() < .7 else r.randrange(2, 3000)
                b, u = (('(-%d)' % k, 'int') if r.random() < .15 else (str(k), 'int') if r.random() < .8 else ('%du' % k, 'unsigned'))
            else:
                b, u = self.expr(d + 2)
                if u in FLOATS: b = '(int)lim(%s)' % b
                b, u = '((int)((%s) & 15) + 1)' % b, 'int'
            return '(%s %s %s)' % (a, op, b), common(t, u)
        if op in ('<<', '>>') and t not in FLOATS:
            t = promote(t); w = 8 * SIZE[t]
            if r.random() < .7: b = str(r.randrange(w))
            else:
                b, u = self.expr(d + 2)
                if u in FLOATS: b = '(int)lim(%s)' % b
                b = '((%s) & %d)' % (b, w - 1)
            if op == '<<' and self.careful: return '(%s)((%s)%s << %s)' % (t, UNSIGNED[t], a, b), t
            return '(%s %s %s)' % (a, op, b), t
        b, u = self.expr(d + 1)
        c = common(t, u)
        if c in FLOATS: return '(%s %s %s)' % (a, op if op in '+-*/' else r.choice('+-*'), b), c
        if self.careful and op in '+-*' and not c.startswith('u'):
            return '(%s)((%s)%s %s (%s)%s)' % (c, UNSIGNED[c], a, op, UNSIGNED[c], b), c
        return '(%s %s %s)' % (a, op, b), c

    def cast(self, to, e, t):
        """e (of type t) as a to, where the conversion is defined"""
        if to in FLOATS: return '(%s)fin(%s)' % (to, e) if t in FLOATS else '(%s)%s' % (to, e)
        if t in FLOATS: return '(%s)(long long)lim(%s)' % (to, e)
        return '(%s)%s' % (to, e)

    def value(self, to, d=1):
        e, t = self.expr(d)
        if to == 'bits': to = 'int'
        if to in FLOATS or t in FLOATS: return self.cast(to, e, t)
        return e

    def call(self, f, d=1):
        args = []
        for p in f.params:
            if isinstance(p, int):
                have = [s[0] for s in self.locals_s + self.gstructs if s[1] == p] + ['%s[%s]' % (n, self.index(c)) for n, s, c in self.sarrays if s == p]
                if not have: return None
                args.append(self.r.choice(have))
            elif p.endswith('*'):
                have = [a for a in self.arrays + self.locals_a if a.type == p[:-1] and a.count >= 16 and a.write]
                if not have: return None
                a = self.r.choice(have)
                args.append(a.text if a.count < 20 or self.chance(.6) else '%s + %d' % (a.text, self.r.randint(1, 4)))
            elif p == 'depth': args.append(str(self.r.randint(0, 7)))
            else: args.append(self.value(p, d))
        self.cost += self.mult * f.cost
        return '%s(%s)' % (f.name, ', '.join(args))

    # ---- statements: lists of lines
    def local(self):
        r, t = self.r, self.type()
        n = self.name('v')
        q = r.random()
        v = '%s%s %s = %s;' % ('volatile ' if q < .04 else '', t, n, self.value(t))
        if .04 <= q < .07 and not self.pure: v = 'static %s %s = %s;' % (t, n, self.const(t))
        self.scopes[-1].append(Var(n, t))
        return v

    def block(self, n):
        self.scopes.append([]); a, s = len(self.locals_a), len(self.locals_s)
        self.depth += 1
        o = []
        for _ in range(n): o += self.stmt()
        self.depth -= 1
        self.scopes.pop(); del self.locals_a[a:], self.locals_s[s:]
        return ['  ' + l for l in o]

    def stmt(self):
        r, q = self.r, self.r.random()
        deep = self.depth > 3 or self.cost > 300000
        if q < .12: return [self.local()]
        if q < .36: return self.assign()
        if q < .5: return self.update()
        if q < .58:
            fs = [f for f in self.funcs if (f.pure or not self.pure) and self.mult * f.cost < 60000]
            if fs:
                f = r.choice(fs); c = self.call(f)
                if c and isinstance(f.ret, int):
                    to = [s[0] for s in self.locals_s if s[1] == f.ret and s[2]]
                    return ['%s = %s;' % (r.choice(to), c)] if to else ['{ S%d %s = %s; mix(sizeof %s); }' % (f.ret, 't', c, 't')] if not self.pure else ['(void)%s;' % c]
                to = [v for s in self.scopes for v in s if v.write]
                if c and to:
                    v = r.choice(to)
                    return ['%s = %s;' % (v.text, self.cast(v.type, c, f.ret) if v.type in FLOATS or f.ret in FLOATS else c)]
            return self.assign()
        if q < .62: return self.struct_stmt()
        if deep: return self.assign()
        if q < .73:
            o = ['if (%s) {' % self.cond()] + self.block(r.randint(1, 3))
            if r.random() < .4: o += ['} else {'] + self.block(r.randint(1, 3))
            return o + ['}']
        if q < .76: return self.carried()
        if q < .79: return self.walk()
        if q < .81: return self.pick()
        if q < .93: return self.loop()
        if q < .95:
            e, t = self.expr(1)
            if t in FLOATS: e = '(int)lim(%s)' % e
            many = r.random() < .5
            o = ['switch ((%s) & %d) {' % (e, 15 if many else 3)]
            for c in r.sample(range(16 if many else 4), r.randint(2, 12 if many else 4)):
                o += ['case %d:' % c] + self.block(1) + (['  break;'] if r.random() < .8 else [])
            if r.random() < .6: o += ['default:'] + self.block(1)
            return o + ['}']
        if q < .965:
            self.labels += 1; l = 'L%d' % self.labels
            return ['if (%s) goto %s;' % (self.cond(), l), '{'] + self.block(r.randint(1, 3)) + ['}', '%s: ;' % l]   # (a block: no variable skipped, then read)
        if q < .98 and self.depth < 3:
            t, n, c = self.type(), self.name('a'), r.choice([4, 8, 16, 20, 40])
            o = ['%s %s[%d] = {%s};' % (t, n, c, ', '.join(self.const(t) for _ in range(r.randint(1, 4))))]
            self.locals_a.append(Var(n, t, True, c))
            return o
        return ['{'] + self.block(r.randint(1, 3)) + ['}']

    def assign(self):
        r = self.r
        v = self.place(True)
        if not v: return [self.local()]
        q = r.random()
        if q < .55 or self.careful and v.type not in FLOATS: return ['%s = %s;' % (v.text, self.value(v.type))]
        if q < .65 and v.type not in FLOATS + ['bits']: return [r.choice(['%s++;', '%s--;', '++%s;', '--%s;']) % v.text]
        if v.type in FLOATS:
            return ['%s = %s;' % (v.text, self.value(v.type))] if q < .8 else \
                   ['%s %s= %s;' % (v.text, r.choice('+-*'), self.value(v.type)), '%s = %sfin(%s);' % (v.text, '(float)' if v.type == 'float' else '', v.text)]
        op = r.choice(['+', '-', '*', '&', '|', '^', '/', '%', '<<', '>>'])
        if op in '/%' and self.msvc and v.type == 'bits': return ['%s = %s %s %d;' % (v.text, self.read(v), op, r.choice(CONSTS[2:]))]
        if op in '/%': return ['%s %s= %d;' % (v.text, op, r.choice(CONSTS[2:]))]
        if op in ('<<', '>>'): return ['%s %s= %d;' % (v.text, op, r.randrange(8 * SIZE[promote(v.type)]))]
        return ['%s %s= %s;' % (v.text, op, self.value('int'))]

    def update(self):
        """if (a[i] > x) s += a[i];  the shapes without a branch"""
        r = self.r
        vs = [v for v in self.scalars(True) if v.type in INTS]
        if not vs: return self.assign()
        v = r.choice(vs); t = promote(v.type)
        e = r.choice(['1', '1', str(r.choice(CONSTS)), None, None])
        p = self.place()
        if e is None: e = p.text if p.type in INTS else '1'
        op = r.choice(['+', '+', '+', '-', '|', '^'])
        if r.random() < .3: p = r.choice([Var('%s[%s]' % (x.text, self.index(x.count)), x.type) for x in self.arrays if x.type in FLOATS] or [p]); e = '1'
        c = '%s %s %s' % (self.read(p), r.choice(['<', '<=', '>', '>=', '==', '!=']), self.expr(3)[0]) if r.random() < .8 else self.cond()
        if r.random() < .2: c = '!(%s)' % c
        if self.careful and op in '+-': s = '%s = (%s)((%s)%s %s (%s)%s);' % (v.text, v.type, 'unsigned long long', v.text, op, 'unsigned long long', e)
        elif e == '1' and op in '+-' and r.random() < .5: s = '%s%s;' % (v.text, op * 2)
        else: s = '%s %s= %s;' % (v.text, op, e)
        o = 'if (%s) %s' % (c, s)
        if r.random() < .15: o += ' else %s' % self.assign()[0] if r.random() < .5 else ''
        return [o]

    def struct_stmt(self):
        r = self.r
        if not self.structs: return self.assign()
        s = r.randrange(len(self.structs))
        if self.depth < 3 and r.random() < .4:
            n = self.name('s')
            self.locals_s.append((n, s, True))
            return ['S%d %s = %s;' % (s, n, self.struct_init(s))]
        have = [x[0] for x in self.locals_s if x[1] == s] + [x[0] for x in self.gstructs if x[1] == s] + ['%s[%s]' % (n, self.index(c)) for n, i, c in self.sarrays if i == s]
        to = [x[0] for x in self.locals_s if x[1] == s and x[2]] + ([] if self.pure else [x[0] for x in self.gstructs if x[1] == s])
        if not have or not to: return self.assign()
        a, b = r.choice(to), r.choice(have)
        if r.random() < .15 and len(to) > 1:
            b = r.choice(to)
            if a != b: return ['{ S%d t = %s; %s = %s; %s = t; }' % (s, a, a, b, b)]
        return ['%s = %s;' % (a, b)]

    def loop(self):
        r = self.r
        i = self.name('i')
        arrays = [a for a in self.locals_a + self.arrays if a.count >= 8]
        wide = r.choice(arrays).count if arrays and r.random() < .7 else r.choice([1, 2, 3, 5, 8, 10, 20, 40])
        if wide > 10 and r.random() < .5: wide -= 3        # (room for a[i + 1] = a[i])
        if self.mult * wide > 3000: wide = r.randint(1, 4)
        it = r.choices(['int', 'unsigned', 'long long', 'size_t', 'short', 'unsigned char'], (12, 3, 2, 3, 1, 1))[0]
        lo = r.choice([0, 0, 0, 0, 1, 2]) if wide > 3 else 0
        hi = str(wide)
        pre = []
        if r.random() < .6:                            # a bound the compiler doesn't know
            n = self.name('n')
            e, t = self.expr(3)
            if t in FLOATS: e = '(int)lim(%s)' % e
            pre = ['int %s = %s;' % (n, 'zero + %d' % wide if r.random() < .5 else '(int)((unsigned)(%s) %% %d)' % (e, wide + 1))]
            self.scopes[-1].append(Var(n, 'int', False)); hi = n
        kind = r.random()
        if kind < .22 and not (self.pure and not self.locals_a):    # fill or copy
            ws = [a for a in self.locals_a + ([] if self.pure else self.arrays) if a.write and a.count >= wide]
            if ws:
                a = r.choice(ws); o1 = r.randint(0, min(3, a.count - wide))
                src = [b for b in self.locals_a + self.arrays if b.type == a.type and b.count >= wide]
                ix = lambda o: i + (' + %d' % o if o else '')
                if src and r.random() < .5:
                    b = a if a in src and r.random() < .5 else r.choice(src); v = '%s[%s]' % (b.text, ix(r.randint(0, min(3, b.count - wide))))
                else:
                    vs = [x.text for s in self.scopes for x in s if x.type == a.type]
                    v = r.choice([self.const(a.type), '0', '0', '-1' if not a.type.startswith('u') else '255'] + vs[:3])
                cmp = r.choice(['<', '<', '<', '!=' if not lo and it != 'unsigned char' else '<', '<='])
                if cmp == '<=': return pre + ['for (%s %s = %d; %s <= %s - 1 && %s > 0; %s++) %s[%s] = %s;' % ('int', i, lo, i, hi, hi, i, a.text, ix(o1), v)]
                if it == 'size_t' or it == 'unsigned': hi = '(%s)%s' % (it, hi)
                self.cost += self.mult * wide
                return pre + ['for (%s %s = %d; %s %s %s; %s++) %s[%s] = %s;' % (it, i, lo, i, cmp, hi, i, a.text, ix(o1), v)]
        m, c = self.mult, self.cost
        self.mult *= wide
        self.cost += self.mult * 4
        self.loops.append((i, wide - 1))
        down = r.random() < .15
        body = self.block(r.randint(1, 4))
        if r.random() < .12: body.insert(r.randrange(len(body) + 1) if all(not l.startswith('   ') for l in body) else 0, '  if (%s) %s;' % (self.cond(), r.choice(['continue', 'break'])))
        if len(body) == 1 and r.random() < .3 and body[0].strip().startswith(('if', '%s' % i)): pass
        self.loops.pop()
        self.mult = m
        step = r.choice([1, 1, 1, 1, 1, 2, 3])
        if down: head = 'for (int %s = %s - 1; %s >= 0; %s) {' % (i, hi, i, i + '--' if step == 1 else '%s -= %d' % (i, step))
        elif r.random() < .1 and not any('continue' in l for l in body):
            self.scopes[-1].append(Var(i, 'int', False))
            if r.random() < .5: return pre + ['int %s = 0;' % i, 'while (%s < %s) {' % (i, hi)] + body + ['  %s++;' % i, '}']
            return pre + ['int %s = 0;' % i, 'if (%s > 0) do {' % hi] + body + ['} while (++%s < %s);' % (i, hi)]
        else: head = 'for (%s %s = %d; %s < %s; %s) {' % (it, i, lo, i, '(%s)%s' % (it, hi) if it in ('size_t', 'unsigned') else hi, i + '++' if step == 1 else '%s += %d' % (i, step))
        return pre + [head] + body + ['}']

    def carried(self):
        """two loops, and a counter (or a pointer) that goes on from one run of the inner loop to the next"""
        r = self.r
        own = self.locals_a + ([] if self.pure else self.arrays)
        arrays = [a for a in own if a.count >= 8]
        if not arrays or self.mult * 64 > 6000: return self.assign()
        a = r.choice(arrays)
        rows = r.randint(1, min(8, a.count // 2)); cols = a.count // rows
        c, y, x = self.name('c'), self.name('y'), self.name('x')
        down = r.random() < .3; kind = r.choice(['int', 'int', 'int', 'unsigned', 'long long', 'short', 'pointer'])
        pointer = kind == 'pointer'
        step = r.choice([1, 1, 1, 2]) if cols > 2 else 1
        most = rows * cols - 1                         # (the last item it reaches)
        o = ['%s%s = %s;' % (a.type + ' *' if pointer else kind + ' ', c, ('%s + %d' % (a.text, most) if down else a.text) if pointer else most if down else 0)]
        n = self.name('n'); o.append('int %s = zero + %d;' % (n, cols if r.random() < .7 else r.randint(0, cols)))
        at = '*%s' % c if pointer else '%s[%s]' % (a.text, c)
        go = '%s%s;' % (c, '--' if down else '++')
        self.loops += [(y, rows - 1), (x, cols - 1)]
        m = self.mult; self.mult *= rows * cols; self.cost += self.mult * 4
        self.scopes.append([])
        if r.random() < .55:                           # written
            one = ['%s = %s;' % (at, self.value(a.type, 2)), go]
            if r.random() < .5 and not any(c2 in one[0].split('=', 1)[1] for c2 in (c,)): one = ['%s = %s;' % ('*%s%s' % (c, '--' if down else '++') if pointer else '%s[%s%s]' % (a.text, c, '--' if down else '++'), one[0].split(' = ', 1)[1][:-1])]
        else:                                          # read
            to = [v for sc in self.scopes for v in sc if v.write and v.type in INTS]
            if to and a.type in INTS: v = r.choice(to); one = ['%s = (%s)(%s + (unsigned long long)%s);' % (v.text, v.type, v.text, at), go]
            else: one = ['if (%s > 1) %s = %s;' % (at, at, self.const(a.type)), go]
        if r.random() < .3: one += self.assign()
        if r.random() < .2: one = ['if (%s) {' % self.cond()] + ['  ' + l for l in one] + ['}']
        if r.random() < .15: one.append('if (%s) break;' % self.cond())
        self.scopes.pop(); self.mult = m; del self.loops[-2:]
        q = r.random()
        if q < .35: inner = ['{ int %s = 0; while (%s < %s) {' % (x, x, n)] + ['  ' + l for l in one] + ['  %s += %d;' % (x, step), '} }']
        elif q < .8: inner = ['for (int %s = 0; %s < %s; %s += %d) {' % (x, x, n, x, step)] + ['  ' + l for l in one] + ['}']
        else: inner = ['for (int %s = %s - 1; %s >= 0; %s -= %d) {' % (x, n, x, x, step)] + ['  ' + l for l in one] + ['}']
        o += ['for (int %s = 0; %s < %d; %s++) {' % (y, y, rows, y)]
        if r.random() < .25: o.append('  if (%s == %d) continue;' % (y, r.randrange(rows)))
        o += ['  ' + l for l in inner] + ['}']
        if not pointer: self.scopes[-1].append(Var(c, kind, False)) if r.random() < .4 else None
        return o

    def walk(self):
        """pointers that go through an array: to fill it, copy from another place (it may overlap) or look for an end"""
        r = self.r
        ws = [a for a in self.locals_a + ([] if self.pure else self.arrays) if a.write and a.count >= 8]
        if not ws: return self.assign()
        a = r.choice(ws); n = r.randint(1, a.count - 3)
        self.cost += self.mult * n
        p, q, e, k = self.name('p'), self.name('q'), self.name('e'), self.name('k')
        o1 = r.randint(0, a.count - n)
        src = [b for b in self.locals_a + self.arrays if b.type == a.type and b.count >= n]
        o = ['%s *%s = %s + %d;' % (a.type, p, a.text, o1), 'int %s = %s;' % (k, 'zero + %d' % n if r.random() < .8 else n)]
        if r.random() < .5:
            b = r.choice(src) if r.random() < .6 else a
            o.append('const %s *%s = %s + %d;' % (a.type, q, b.text, r.randint(0, b.count - n))); v = '*%s++' % q
        else: v = self.value(a.type, 2) if r.random() < .4 else r.choice(['0', '0', '1', self.const(a.type)])
        f = r.randrange(6)
        if f < 2: o += ['%s *%s = %s + %s;' % (a.type, e, p, k)]
        o += [['while (%s < %s) *%s++ = %s;' % (p, e, p, v)], ['for (; %s != %s; %s++) *%s = %s;' % (p, e, p, p, v)], ['while (%s--) *%s++ = %s;' % (k, p, v)],
              ['while (%s-- > 0) *%s++ = %s;' % (k, p, v)], ['do *%s++ = %s; while (--%s);' % (p, v, k)], ['for (int j = 0; j < %s; j++) *%s++ = %s;' % (k, p, v)]][f]
        if r.random() < .5 and a.type in INTS and not self.pure: o.append('mix((unsigned long long)(%s - %s));' % (p, a.text))
        return ['{'] + ['  ' + l for l in o] + ['}']

    def pick(self):
        """min, max, a limit, an absolute value"""
        r = self.r
        to = [v for s in self.scopes for v in s if v.write] or ([] if self.pure else self.globals)
        if not to: return self.assign()
        v = r.choice(to); x, y = self.name('x'), self.name('y')
        o = ['{ %s %s = %s, %s = %s;' % (v.type, x, self.value(v.type, 2), y, self.value(v.type, 2))]
        c = r.choice(['<', '>', '<=', '>=', '==', '!='])
        o.append('  ' + r.choice(['%s = %s %s %s ? %s : %s; }' % (v.text, x, c, y, x, y), '%s = %s %s %s ? %s : %s; }' % (v.text, x, c, y, y, x),
                                  'if (%s %s %s) %s = %s; %s = %s; }' % (x, c, y, x, y, v.text, x), '%s = %s; if (%s %s %s) %s = %s; }' % (v.text, y, x, c, v.text, v.text, x)]))
        return o

    # ---- functions
    def function(self):
        r, n = self.r, self.name('f')
        q = r.random()
        leaf = q < .35
        self.pure = leaf or q < .6
        rec = q > .9
        params, names = [], []
        for _ in range(r.choice([1, 1, 2, 2, 3, 3, 4, 5, 8, 11]) if not leaf else r.randint(1, 3)):
            p = r.random()
            if p < .25 and self.structs: params.append(r.randrange(len(self.structs)))
            elif p < .35 and not self.pure: params.append(r.choice([a.type for a in self.arrays if a.count >= 20] or ['int']) + '*')
            else: params.append(self.type())
        if rec: params.append('depth')
        ret = r.randrange(len(self.structs)) if self.structs and r.random() < .25 else self.type()
        self.scopes, self.locals_s, self.locals_a, self.loops = [[]], [], [], []
        self.cost, self.mult, self.depth, self.labels = 3, 1, 1, 0
        sig = []
        for k, p in enumerate(params):
            x = '%s%d' % ('d' if p == 'depth' else 'p', k)
            if isinstance(p, int): sig.append('S%d %s' % (p, x)); self.locals_s.append((x, p, True))
            elif p == 'depth': sig.append('int ' + x); self.scopes[0].append(Var(x, 'int', False))
            elif p.endswith('*'): sig.append('%s *%s' % (p[:-1], x)); self.locals_a.append(Var(x, p[:-1], True, 16))
            else: sig.append('%s %s' % (p, x)); self.scopes[0].append(Var(x, p))
        rt = 'S%d' % ret if isinstance(ret, int) else ret
        o = ['static %s%s %s(%s) {' % ('inline ' if r.random() < .1 else '', rt, n, ', '.join(sig))]
        body = []
        if isinstance(ret, int):
            body.append('  S%d r = %s;' % (ret, self.struct_init(ret))); self.locals_s.append(('r', ret, True))
        self.depth = 1
        me = Func(n, ret, params, self.pure, 1)
        for _ in range(r.randint(0, 2) if leaf else r.randint(2, 7)): body += ['  ' + l for l in self.stmt()]
        if rec:
            me.cost = 1
            a = self.call(Func(n, ret, params[:-1], self.pure, 1))
            if a:
                a = a[:-1] + ', %s - 1)' % sig[-1].split()[-1]
                if isinstance(ret, int): body.append('  if (%s > 0) r = %s;' % (sig[-1].split()[-1], a))
                else:
                    x = self.name('v'); self.scopes[0].append(Var(x, ret))
                    body.append('  %s %s = %s;' % (ret, x, self.const(ret)))
                    body.append('  if (%s > 0) %s = %s;' % (sig[-1].split()[-1], x, a))
            self.cost *= 8
        if isinstance(ret, int):
            for v in r.sample(self.fields(ret, 'r'), min(3, len(self.fields(ret, 'r')))): body.append('  %s = %s;' % (v.text, self.value(v.type)))
            body.append('  return r;')
        elif r.random() < .1: body += ['  if (%s) return %s;' % (self.cond(), self.value(ret)), '  return %s;' % self.value(ret)]
        else: body.append('  return %s;' % self.value(ret))
        self.out += o + body + ['}']
        me.cost = self.cost + 3
        self.funcs.append(me)

    def program(self):
        r = self.r
        self.out = ['/* %sseed %s */' % ('careful, ' if self.careful else '', self.seed)] + HEAD.rstrip().split('\n') + ['static volatile int zero = 0;']
        for _ in range(r.randint(0, 3)): self.make_struct()
        for _ in range(r.randint(2, 7)):
            t, n = self.type(), self.name('g')
            self.out.append('static %s %s = %s;' % (t, n, self.const(t))); self.globals.append(Var(n, t))
        for k in range(r.randint(2, 5)):
            t, n, c = self.type() if k or not self.arrays else self.arrays[0].type, self.name('ga'), r.choice([8, 16, 20, 33, 64, 100, 200])
            if k == 1: t, c = self.arrays[0].type, max(c, 20)
            self.out.append('static %s %s[%d]%s;' % (t, n, c, ' = {%s}' % ', '.join(self.const(t) for _ in range(r.randint(1, 5))) if r.random() < .5 else ''))
            self.arrays.append(Var(n, t, True, c))
        for s in range(len(self.structs)):
            n = self.name('gs'); self.out.append('static S%d %s = %s;' % (s, n, self.struct_init(s))); self.gstructs.append((n, s, True))
            if r.random() < .5:
                n, c = self.name('gt'), r.choice([4, 10, 16]); self.out.append('static S%d %s[%d];' % (s, n, c)); self.sarrays.append((n, s, c))
        if r.random() < .3:
            self.out += ['static long long sum(int n, ...) {', '  va_list ap; long long s = 0; va_start(ap, n);',
                         '  for (int i = 0; i < n; i++) s = s * 3 % 1000003 + (i % 3 == 2 ? (long long)lim(va_arg(ap, double)) : i % 3 ? va_arg(ap, long long) % 1000 : va_arg(ap, int) % 1000);',
                         '  va_end(ap); return s;', '}']
            va = True
        else: va = False
        for _ in range(r.randint(2, 7)): self.function()
        ptrs = [f for f in self.funcs if all(p in INTS + FLOATS for p in f.params) and f.ret in INTS + FLOATS]
        self.pure = False
        self.scopes, self.locals_s, self.locals_a, self.loops = [[]], [], [], []
        self.cost, self.mult, self.depth, self.labels = 0, 4, 1, 0
        self.out += ['static void step(int round) {']
        self.scopes[0].append(Var('round', 'int', False))
        for a in self.arrays:                          # (values of all sizes)
            v = self.r.choice(['(%s)((k * 7919 + round) %% 251 - 99)', '(%s)(k * 40503 + round * 77)', '(%s)(k - round)'])
            self.out.append('  for (int k = 0; k < %d; k++) %s[k] = %s;' % (a.count, a.text, v % a.type))
            if a.type in FLOATS and r.random() < .5: self.out.append('  for (int k = 3; k < %d; k += %d) %s[k] = 0.0 / zero;' % (a.count, r.randint(2, 7), a.text))   # (NaNs)
        if ptrs and r.random() < .5:
            f = r.choice(ptrs); same = [g for g in ptrs if g.params == f.params and g.ret == f.ret]
            self.out.append('  %s (*fp)(%s) = round %% 2 ? %s : %s;' % (f.ret, ', '.join(f.params), r.choice(same).name, f.name))
            c = self.call(f)
            if c: self.out.append('  mix(%s);' % ('bits(fp%s)' if f.ret in FLOATS else '(unsigned long long)fp%s') % c[len(f.name):])
        for _ in range(r.randint(3, 9)): self.out += ['  ' + l for l in self.stmt()]
        for f in self.funcs:
            c = self.call(f) if self.cost < 2000000 else None
            if c and isinstance(f.ret, int): self.out.append('  %s = %s;' % ([n for n, s, _ in self.gstructs if s == f.ret][0], c))
            elif c: self.out.append('  mix(%s);' % (('bits(%s)' if f.ret in FLOATS else '(unsigned long long)%s') % c))
        if va: self.out.append('  mix((unsigned long long)sum(5, %s, (long long)%s, (double)%s, (int)%s, (long long)%s));' % (
            self.r.randrange(100), self.value('long long', 2), self.r.randrange(9), self.value('int', 3), self.value('long long', 3)))
        self.out += ['}', 'int main(void) {', '  for (int round = 0; round < 4; round++) {', '    step(round);', '    printf("%d %llx\\n", round, hash);', '  }']
        for v in self.globals + sum((self.fields(s, n) for n, s, _ in self.gstructs), []): self.show(v)
        for a in self.arrays: self.out.append('  for (int k = 0; k < %d; k++) mix(%s);  printf("%s %%llx\\n", hash);' % (a.count, ('bits(%s[k])' if a.type in FLOATS else '(unsigned long long)%s[k]') % a.text, a.text))
        for n, s, c in self.sarrays:
            for v in self.fields(s, n + '[k]'): self.out.append('  for (int k = 0; k < %d; k++) mix(%s);' % (c, ('bits(%s)' if v.type in FLOATS else '(unsigned long long)%s') % v.text))
        self.out += ['  printf("%llx\\n", hash);', '  return 0;', '}']
        return '\n'.join(self.out) + '\n'

    def show(self, v):
        if v.type in FLOATS: self.out.append('  printf("%s %%llx\\n", bits(%s));' % (v.text, v.text))
        else: self.out.append('  printf("%s %%lld\\n", (long long)%s);' % (v.text, v.text))


def generate(seed, msvc=False):
    g = Gen(seed, msvc)
    g.seed = seed
    return g.program()


if __name__ == '__main__':
    sys.stdout.write(generate(int(sys.argv[1]) if len(sys.argv) > 1 else random.randrange(2 ** 31), '--msvc' in sys.argv))
