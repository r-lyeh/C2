#!/usr/bin/env python3
"""Differential testing: random C programs, run by C² in all its ways (JIT at each -O, -g, -gg, the interpreter,
c2 -C...) and by a C compiler; any difference in what they print is a C² bug, or undefined behavior slipping through.
The programs come from fuzzgen.py, next to this, or from Csmith or YARPGen when given.

    python tests/fuzz.py                                            # 200 programs of ours
    python tests/fuzz.py --time 3600 --jobs 8                       # for an hour
    python tests/fuzz.py --seed 12345 -n 1                          # one program again
    python tests/fuzz.py --csmith ~/csmith/bin/csmith -n 200
    python tests/fuzz.py --yarpgen ~/yarpgen/build/yarpgen -n 100 --modes jit,c

A difference is kept in tests/fuzz-failures/NAME_SEED/: prog.c, each runner's output, and small.c, the program cut down
to the few lines that still show it (--no-reduce: not).

Csmith: https://github.com/csmith-project/csmith (its runtime/ headers: found next to the binary, in
$CSMITH_HOME/include, or by --csmith-include).  YARPGen: https://github.com/intel/yarpgen (v2, run as
`yarpgen --std=c`: driver.c, func.c and init.h, compiled here as one file).  Neither is built in.

The reference: --cc (default cc, or cl on Windows) without optimization, whose output must match the optimized one (else
the program has undefined behavior and is skipped).  Modes: jit (c2), O0, O1, O3, g (-g), gg (-gg; only programs of ours
without signed overflow), interp (-i), lazy, eager, det, c (c2 -C, then --cc).
"""
import argparse, os, random, re, shutil, subprocess, sys, tempfile, threading, time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
import fuzzgen
EXE = '.exe' if os.name == 'nt' else ''
FAILS = os.path.join(HERE, 'fuzz-failures')
FLAGS = {'jit': [], 'O0': ['-O0'], 'O1': ['-O1'], 'O3': ['-O3'], 'g': ['-g'], 'gg': ['-gg'], 'interp': ['-i'], 'lazy': ['-lazy'],
         'eager': ['-eager'], 'det': ['-det']}


def run(cmd, cwd, timeout, shell=False):
    """(output, None) or (None, why): what it printed, or why there is nothing to compare"""
    try:
        p = subprocess.run(cmd, cwd=cwd, capture_output=True, timeout=timeout, shell=shell)
    except subprocess.TimeoutExpired:
        return None, 'timeout'
    if p.returncode != 0:
        err = p.stderr.decode(errors='replace').strip().splitlines()
        err = [l for l in err if ' warning: ' not in l] or err
        return None, 'exit %d%s' % (p.returncode, (': ' + err[0][:200]) if err else '')
    return p.stdout.decode(errors='replace').replace('\r\n', '\n'), None


def is_cl(a): return re.match(r'"?(.*[\\/])?cl(\.exe)?"?( |$)', a.cc) is not None


def compile_c(a, level, files, exe, d, obj=False):
    """the reference compiler, at level 0, 1 or 2 (obj: an object file): why it failed, or None"""
    q = ' '.join('"%s"' % f for f in files)
    if is_cl(a):
        c = '%s %s %s %s"%s"' % (a.cc, ('/Od', '/O1', '/O2')[level], q, '/c /Fo' if obj else '/Fe', exe)
    else:
        c = '%s -O%d %s %s -o "%s"%s' % (a.cc, level, '-c' if obj else '', q, exe, '' if obj else ' -lm')
    return run(c, d, 120, shell=True)[1]


def csmith_include(a):
    if a.csmith_include: return a.csmith_include
    home = os.environ.get('CSMITH_HOME')
    exe = shutil.which(a.csmith) or a.csmith
    for d in ([os.path.join(home, 'include'), os.path.join(home, 'runtime')] if home else []) + [
            os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(exe))), 'include'),
            os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(exe))), 'include', 'csmith'),
            os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(exe))), 'runtime'),
            '/usr/include/csmith', '/usr/local/include/csmith']:
        if os.path.exists(os.path.join(d, 'csmith.h')): return d
    sys.exit('csmith.h not found: give --csmith-include DIR (Csmith\'s runtime/ or include/)')


def generate(a, seed, d):
    """one program in d: its path, or None (the generator failed)"""
    if not a.csmith and not a.yarpgen:
        src = os.path.join(d, 'prog.c')
        open(src, 'w', newline='\n').write(fuzzgen.generate(seed, is_cl(a)))
        return src
    if a.csmith:
        src = os.path.join(d, 'prog.c')
        opts = (a.gen_args or '--no-packed-struct --no-bitfields --max-funcs 8').split()   # (packed: a GCC extension)
        out, why = run([a.csmith, '--seed', str(seed)] + opts, d, 60)
        if out is None: return None
        open(src, 'w', newline='\n').write(out)
        return src
    out, why = run([a.yarpgen, '--std=c', '--seed=%d' % seed, '--out-dir=' + d] + (a.gen_args or '').split(), d, 60)
    if out is None or not os.path.exists(os.path.join(d, 'driver.c')): return None
    src = os.path.join(d, 'prog.c')                    # one translation unit: c2 runs one file
    open(src, 'w', newline='\n').write('#include "driver.c"\n#include "func.c"\n')
    return src


def reference(a, src, inc, d, tag='ref'):
    """what the C compiler's program prints, or (None, why)"""
    got = []
    for level in (0, 2):                               # twice: undefined behavior differs
        exe = os.path.join(d, '%s%d%s' % (tag, level, EXE))
        why = compile_c(a, level, inc + [src], exe, d)
        got.append(run([exe], d, a.timeout) if not why else (None, 'cc: ' + why))
        if got[-1][0] is None: return got[-1]
    return got[0] if got[0][0] == got[1][0] else (None, 'cc unoptimized and optimized differ: undefined behavior')


def run_mode(a, m, src, inc, d, tag='gen'):
    if m != 'c': return run([a.c2] + FLAGS[m] + inc + [src], d, a.timeout * (10 if m == 'interp' else 3 if m in ('g', 'gg', 'O0') else 1))
    text, why = run([a.c2, '-C'] + inc + [src], d, 120)
    if text is None: return None, 'c2 -C: ' + why
    csrc, exe = os.path.join(d, tag + '.c'), os.path.join(d, tag + EXE)
    open(csrc, 'w', newline='\n').write(text)
    why = compile_c(a, 1, [csrc, a.rt], exe, d)
    return run([exe], d, a.timeout) if not why else (None, 'cc: ' + why)


def reduce(a, text, mode, first, inc, d):
    """the program with all that isn't needed for the difference gone: lines, blocks, then parts of expressions"""
    end = time.time() + a.reduce_time
    src = os.path.join(d, 'small.c')
    kind = lambda why: None if not why else re.sub(r'[0-9]+|\'.*?\'|".*?"', '', why.split(': ', 1)[1] if ': ' in why else why)[:60]
    san = '' if ' /' in a.cc else ' -fsanitize=undefined,address -fno-sanitize=signed-integer-overflow -fno-sanitize-recover=all'
    if san:                                            # (a compiler with sanitizers: no cut may bring undefined behavior in)
        open(src, 'w', newline='\n').write(text)
        if run('%s -O1%s "%s" -o "%s" -lm' % (a.cc, san, src, os.path.join(d, 'san' + EXE)), d, 120, shell=True)[1]: san = ''
    def bad(lines):
        if time.time() > end: return False
        open(src, 'w', newline='\n').write('\n'.join(lines) + '\n')
        out, why = run_mode(a, mode, src, inc, d, 'smallgen')
        if kind(why) != first: return False            # (the same way of failing, or it's another bug)
        if san:
            exe = os.path.join(d, 'san' + EXE)
            if run('%s -O1 -Werror=return-type -Werror=uninitialized%s %s "%s" -o "%s" -lm' % (a.cc, san, ' '.join(inc), src, exe), d, 120, shell=True)[1]: return False
            if run([exe], d, a.timeout)[1]: return False
        want, _ = reference(a, src, inc, d, 'smallref')
        return want is not None and want != out
    first = kind(first)
    L = text.rstrip('\n').split('\n')
    if not bad(L): return None
    def block(L, i):                                   # the line's block: to the line that closes it
        n = 0
        for j in range(i, len(L)):
            n += L[j].count('{') - L[j].count('}')
            if n <= 0: return j
        return i
    for turn in range(4):
        before = '\n'.join(L)
        i = 0
        while i < len(L):                              # a function, a loop, an if: whole, or its inside alone
            j = block(L, i)
            if j > i:
                for T in (L[:i] + L[j + 1:], L[:i] + L[i + 1:j] + L[j + 1:]):
                    if bad(T): L = T; break
                else: i += 1
            else: i += 1
        n = max(1, len(L) // 4)
        while n:
            i = 0
            while i < len(L):
                T = L[:i] + L[i + n:]
                if bad(T): L = T
                else: i += n
            n //= 2
        for i in range(len(L)):                        # (...) as one of its parts, or a small number
            again = not L[i].startswith(('#', 'static void mix', 'static double', 'static unsigned long long'))
            while again:
                again, s, stack, spans = False, L[i], [], []
                for k, c in enumerate(s):
                    if c == '(': stack.append(k)
                    elif c == ')' and stack: spans.append((stack.pop(), k + 1))
                for x, y in sorted(spans, key=lambda p: p[0] - p[1]):
                    inner = [s[u:v] for u, v in spans if x < u and v < y]
                    for r in ['1', '0'] + sorted(inner, key=len)[-3:]:
                        if len(r) < y - x and bad(L[:i] + [s[:x] + r + s[y:]] + L[i + 1:]):
                            L[i] = s[:x] + r + s[y:]; again = True; break
                    if again: break
        if '\n'.join(L) == before or time.time() > end: break
    return '\n'.join(L) + '\n'


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    g = ap.add_mutually_exclusive_group()
    g.add_argument('--csmith', help='the csmith binary (default: our own generator, fuzzgen.py)')
    g.add_argument('--yarpgen', help='the yarpgen (v2) binary')
    ap.add_argument('--csmith-include', help="the directory with Csmith's csmith.h")
    ap.add_argument('--gen-args', help='options for the generator (Csmith default: --no-packed-struct --no-bitfields --max-funcs 8)')
    ap.add_argument('-n', type=int, help='programs (default 200)')
    ap.add_argument('--time', type=float, help='seconds: as many programs as fit')
    ap.add_argument('--jobs', type=int, default=os.cpu_count() or 1, help='programs at once (default: the processors)')
    ap.add_argument('--seed', type=int, help='the first seed (default: random); the others follow it')
    ap.add_argument('--modes', default='jit,O0,O1,g,gg,interp,det,c', help=' '.join(FLAGS) + ' c (default jit,O0,O1,g,gg,interp,det,c)')
    ap.add_argument('--c2', default=os.path.join(ROOT, 'c2' + EXE))
    ap.add_argument('--cc', default='cl /nologo /w /fp:precise' if os.name == 'nt' else 'cc -w -fwrapv -ffp-contract=off -fno-strict-aliasing',
                    help='the reference C compiler, its optimization level added (default %(default)s)')
    ap.add_argument('--no-reduce', action='store_true', help='keep a failing program as it is')
    ap.add_argument('--reduce-time', type=float, default=300, help='seconds for cutting one down (default 300)')
    ap.add_argument('-v', action='store_true', help='a line for each program, not only for the failures')
    ap.add_argument('--timeout', type=float, default=20, help='seconds per run (default 20)')
    ap.add_argument('--keep', action='store_true', help='keep the temporary folder')
    a = ap.parse_args()
    if not os.path.exists(a.c2): sys.exit('%s not found: build c2 first (make)' % a.c2)
    gen = a.csmith or a.yarpgen
    if gen and not (shutil.which(gen) or os.path.exists(gen)): sys.exit('%s not found' % gen)
    if a.n is None: a.n = 10 ** 9 if a.time else 200
    inc = ['-I' + csmith_include(a)] if a.csmith else []
    modes = a.modes.split(',')
    for m in modes:
        if m not in FLAGS and m != 'c': sys.exit("no mode '%s': %s c" % (m, ' '.join(FLAGS)))
    seed0 = a.seed if a.seed is not None else random.randrange(1, 2**31)
    tmp = tempfile.mkdtemp(prefix='c2-fuzz-')
    a.rt = os.path.join(tmp, 'c2_rt.c')
    if 'c' in modes:
        out, why = run([a.c2, '-b'], tmp, 60)
        if out is None: sys.exit('c2 -b: ' + why)
        open(a.rt, 'w', newline='\n').write(out)
        obj = a.rt[:-2] + ('.obj' if os.name == 'nt' else '.o')   # (compiled once)
        why = compile_c(a, 1, [a.rt], obj, tmp, True)
        if why: sys.exit('c2_rt.c: ' + why)
        a.rt = obj
    name = os.path.basename(gen).split('.')[0] if gen else 'c2'
    stats = {'same': 0, 'differ': 0, 'skipped': 0}
    t0, lock = time.time(), threading.Lock()
    print('%s, seeds from %d, modes %s' % (name if gen else 'fuzzgen.py', seed0, ','.join(modes)), flush=True)
    def say(kind, text):
        with lock:
            stats[kind] += 1
            n = sum(stats.values())
            if text and (a.v or kind != 'same'): print(text, flush=True)
            elif n % 100 == 0: print('%d programs, %d differ, %.0fs' % (n, stats['differ'], time.time() - t0), flush=True)
    def one(seed):
        if a.time and time.time() - t0 > a.time: return
        d = os.path.join(tmp, str(seed)); os.makedirs(d)
        try: check(seed, d)
        except Exception as e: say('skipped', '%d: %s: %s' % (seed, type(e).__name__, e))
        if not a.keep: shutil.rmtree(d, ignore_errors=True)
    def check(seed, d):
        src = generate(a, seed, d)
        if not src: return say('skipped', '%d: the generator failed' % seed)
        want, why = reference(a, src, inc, d)
        if want is None: return say('skipped', '%d: skipped (%s)' % (seed, why))
        text = open(src).read()
        got = {m: run_mode(a, m, src, inc, d) for m in modes if m != 'gg' or text.startswith('/* careful')}
        bad = {m: w for m, (o, w) in got.items() if o != want}
        if not bad: return say('same', '%d: ok' % seed)
        keep = os.path.join(FAILS, '%s_%d' % (name, seed))
        shutil.rmtree(keep, ignore_errors=True)
        shutil.copytree(d, keep, ignore=shutil.ignore_patterns('ref*', '*.exe', '*.obj', 'gen'))
        open(os.path.join(keep, 'expected.txt'), 'w').write(want)
        for m, (o, w) in got.items():
            open(os.path.join(keep, m + '.txt'), 'w').write(o if o is not None else '(%s)\n' % w)
        say('differ', '%d: DIFFERS in %s -> %s' % (seed, ', '.join('%s (%s)' % (m, w or 'other output') for m, w in bad.items()), os.path.relpath(keep)))
        if a.no_reduce or a.yarpgen: return            # (yarpgen's: three files)
        m = next(iter(bad))
        small = reduce(a, text, m, bad[m], inc, d)
        if small:
            open(os.path.join(keep, 'small.c'), 'w', newline='\n').write(small)
            with lock: print('%d: cut to %d lines (%s): %s' % (seed, small.count('\n'), m, os.path.relpath(os.path.join(keep, 'small.c'))), flush=True)
    try:
        with ThreadPoolExecutor(a.jobs) as pool:
            k = 0
            while k < a.n and not (a.time and time.time() - t0 > a.time):
                list(pool.map(one, range(seed0 + k, seed0 + min(k + 4 * a.jobs, a.n)))); k += 4 * a.jobs
    except KeyboardInterrupt: pass
    print('\n%d same, %d differ, %d skipped in %.0fs' % (stats['same'], stats['differ'], stats['skipped'], time.time() - t0))
    if not a.keep: shutil.rmtree(tmp, ignore_errors=True)
    sys.exit(1 if stats['differ'] else 0)


if __name__ == '__main__':
    main()
