#!/usr/bin/env python3
"""Differential testing: random C programs from Csmith or YARPGen, run by C² (JIT, interpreter, c2 -C)
and by a C compiler; any difference in what they print (the programs print a checksum of their globals)
is a C² bug, or a generator's undefined behavior slipping through.  A difference is kept in
tests/fuzz-failures/ (the program, each runner's output) to reduce, e.g. with C-Reduce.

    python tests/fuzz.py --csmith ~/csmith/bin/csmith -n 200
    python tests/fuzz.py --yarpgen ~/yarpgen/build/yarpgen -n 100 --modes jit,c
    python tests/fuzz.py --csmith csmith --seed 12345 -n 1          # one program again

Csmith: https://github.com/csmith-project/csmith (its runtime/ headers: found next to the binary, in
$CSMITH_HOME/include, or by --csmith-include).  YARPGen: https://github.com/intel/yarpgen (v2, run as
`yarpgen --std=c`: driver.c, func.c and init.h, compiled here as one file).  Neither is built in.

The reference: --cc (default `cc -O0 -w`), whose output must also match `cc -O2` (else the program has
undefined behavior and is skipped).  Modes: jit (c2), interp (c2 -i), c (c2 -C, then --cc), lazy, det.
"""
import argparse, os, random, shutil, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
EXE = '.exe' if os.name == 'nt' else ''
FAILS = os.path.join(HERE, 'fuzz-failures')


def run(cmd, cwd, timeout, shell=False):
    """(output, None) or (None, why): what it printed, or why there is nothing to compare"""
    try:
        p = subprocess.run(cmd, cwd=cwd, capture_output=True, timeout=timeout, shell=shell)
    except subprocess.TimeoutExpired:
        return None, 'timeout'
    if p.returncode != 0:
        err = p.stderr.decode(errors='replace').strip().splitlines()
        return None, 'exit %d%s' % (p.returncode, (': ' + err[0][:200]) if err else '')
    return p.stdout.decode(errors='replace').replace('\r\n', '\n'), None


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


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument('--csmith', help='the csmith binary')
    g.add_argument('--yarpgen', help='the yarpgen (v2) binary')
    ap.add_argument('--csmith-include', help="the directory with Csmith's csmith.h")
    ap.add_argument('--gen-args', help='options for the generator (Csmith default: --no-packed-struct --no-bitfields --max-funcs 8)')
    ap.add_argument('-n', type=int, default=50, help='programs (default 50)')
    ap.add_argument('--seed', type=int, help='the first seed (default: random); the others follow it')
    ap.add_argument('--modes', default='jit,interp,c', help='jit interp c lazy det (default jit,interp,c)')
    ap.add_argument('--c2', default=os.path.join(ROOT, 'c2' + EXE))
    ap.add_argument('--cc', default='cc -w', help='the reference C compiler (with -O0 and -O2 added; default cc -w)')
    ap.add_argument('--timeout', type=float, default=20, help='seconds per run (default 20)')
    ap.add_argument('--keep', action='store_true', help='keep the temporary folder')
    a = ap.parse_args()
    if not os.path.exists(a.c2): sys.exit('%s not found: build c2 first (make)' % a.c2)
    gen = a.csmith or a.yarpgen
    if not (shutil.which(gen) or os.path.exists(gen)): sys.exit('%s not found' % gen)
    inc = ['-I' + csmith_include(a)] if a.csmith else []
    modes = a.modes.split(',')
    seed0 = a.seed if a.seed is not None else random.randrange(1, 2**31)
    tmp = tempfile.mkdtemp(prefix='c2-fuzz-')
    rt = os.path.join(tmp, 'c2_rt.c')
    if 'c' in modes:
        out, why = run([a.c2, '-b'], tmp, 60)
        if out is None: sys.exit('c2 -b: ' + why)
        open(rt, 'w', newline='\n').write(out)
    stats = {'same': 0, 'differ': 0, 'skipped': 0}
    t0 = time.time()
    print('%s, seeds %d..%d, modes %s' % (os.path.basename(gen), seed0, seed0 + a.n - 1, ','.join(modes)), flush=True)
    for k in range(a.n):
        seed = seed0 + k
        d = os.path.join(tmp, str(seed)); os.makedirs(d)
        src = generate(a, seed, d)
        if not src:
            stats['skipped'] += 1; print('%d: the generator failed' % seed, flush=True); continue
        ref = {}
        for opt in ('-O0', '-O2'):                       # the reference, twice: undefined behavior differs
            exe = os.path.join(d, 'ref' + opt + EXE)
            _, why = run('%s %s %s %s -o "%s" -lm' % (a.cc, opt, ' '.join(inc), src, exe), d, 120, shell=True)
            ref[opt] = run([exe], d, a.timeout) if not why else (None, 'cc: ' + why)
        (want, why0), (want2, _) = ref['-O0'], ref['-O2']
        if want is None or want != want2:
            stats['skipped'] += 1
            print('%d: skipped (%s)' % (seed, why0 or 'cc -O0 and -O2 differ: undefined behavior'), flush=True)
            continue
        got = {}
        for m in modes:
            if m == 'c':
                gen_c, why = run([a.c2, '-C'] + inc + [src], d, 120)
                if gen_c is None: got[m] = (None, 'c2 -C: ' + why); continue
                csrc, exe = os.path.join(d, 'gen.c'), os.path.join(d, 'gen' + EXE)
                open(csrc, 'w', newline='\n').write(gen_c)
                _, why = run('%s -O1 "%s" "%s" -o "%s" -lm' % (a.cc, csrc, rt, exe), d, 120, shell=True)
                got[m] = run([exe], d, a.timeout) if not why else (None, 'cc: ' + why)
            else:
                flag = {'jit': [], 'interp': ['-i'], 'lazy': ['-lazy'], 'det': ['-det']}[m]
                got[m] = run([a.c2] + flag + inc + [src], d, a.timeout * (10 if m == 'interp' else 1))
        bad = {m: (o, w) for m, (o, w) in got.items() if o != want}
        if not bad:
            stats['same'] += 1; print('%d: ok' % seed, flush=True); continue
        stats['differ'] += 1
        keep = os.path.join(FAILS, '%s_%d' % (os.path.basename(gen).split('.')[0], seed))
        shutil.rmtree(keep, ignore_errors=True)
        shutil.copytree(d, keep, ignore=shutil.ignore_patterns('ref*', 'gen' + EXE if EXE else 'gen'))
        open(os.path.join(keep, 'expected.txt'), 'w').write(want)
        for m, (o, w) in got.items():
            open(os.path.join(keep, m + '.txt'), 'w').write(o if o is not None else '(%s)\n' % w)
        print('%d: DIFFERS in %s -> %s' % (seed, ', '.join('%s (%s)' % (m, w or 'other output') for m, (o, w) in bad.items()),
                                          os.path.relpath(keep)), flush=True)
        shutil.rmtree(d, ignore_errors=True)
    print('\n%d same, %d differ, %d skipped in %.0fs' % (stats['same'], stats['differ'], stats['skipped'], time.time() - t0))
    if not a.keep: shutil.rmtree(tmp, ignore_errors=True)
    sys.exit(1 if stats['differ'] else 0)


if __name__ == '__main__':
    main()
