#!/usr/bin/env python3
"""Run MIR's C benchmarks with C² and other compilers, check the output, compare times.

    python bench.py                                  # c2 (+ c2m if found) on the default suite
    python bench.py --cc "cl=cl /nologo /O2 /Fe{exe} {src}" --cc "clang=clang-cl /O2 /Fe{exe} {src}"
    python bench.py -k nbody --repeat 3

Each benchmark is NAME.c with NAME.arg (a shell snippet that echoes the arguments) and, usually,
NAME.expect (expected stdout).  tests/benchmarks-cpp has pairs, NAME.cpp and the same program in C², NAME.c2:
    python3 tests/bench.py tests/benchmarks-cpp --c2m "" --cc "g++ -O2=g++ -O2 -w -o {exe} {src}"
  JIT runners (c2, c2m) are timed compile+run; --cc compilers are
built first and only the run is timed.  Results: a table on stdout and bench_results.csv.

Where `perf` works (Linux), each run is also counted in instructions (perf stat -e instructions:u);
on Windows in CPU cycles (QueryProcessCycleTime, the process's own, all its threads).  Either is steadier
than seconds on a busy or throttled machine, so a 2% change shows.  --counts off: seconds only.
"""
import argparse, os, re, shutil, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
EXE = '.exe' if os.name == 'nt' else ''
ROOT = os.path.dirname(HERE)                               # repo root: c2.exe, c2m.exe
DEFAULT_DIR = os.path.join(HERE, 'benchmarks')             # MIR's c-benchmarks
SKIP = {'oggenc', 'except'}   # oggenc: huge, needs input file; except: setjmp/longjmp
if os.name == 'nt': SKIP.add('bzip2')   # its Unix headers


def bench_args(path):
    """the .arg files are shell snippets like `echo 5000000`; take the last echoed value"""
    if not os.path.exists(path):
        return []
    found = re.findall(r'echo\s+([^\n;]+)', open(path).read())
    return found[-1].split() if found else []


def find_tool(name):
    for cand in (os.path.join(ROOT, name + EXE), shutil.which(name)):
        if cand and os.path.exists(cand):
            return cand
    return None


def perf_works():
    """perf stat counts user instructions here (installed, and perf_event_paranoid lets us)"""
    if os.name == 'nt' or not shutil.which('perf'):
        return False
    fd, out = tempfile.mkstemp(prefix='c2-perf-'); os.close(fd)
    try:
        p = subprocess.run(['perf', 'stat', '-x,', '-e', 'instructions:u', '-o', out, '--', 'true'], capture_output=True, timeout=20)
        return p.returncode == 0 and read_count(out) is not None
    except (OSError, subprocess.TimeoutExpired):
        return False
    finally:
        os.remove(out)


def cycles_work():
    """Windows: QueryProcessCycleTime answers for a process of ours"""
    if os.name != 'nt':
        return False
    try:
        import ctypes
        n = ctypes.c_ulonglong(0)
        return bool(ctypes.windll.kernel32.QueryProcessCycleTime(ctypes.windll.kernel32.GetCurrentProcess(), ctypes.byref(n)))
    except (OSError, AttributeError):
        return False


def process_cycles(p):
    """the CPU cycles a finished process used (its handle still open: Popen keeps it until collected)"""
    import ctypes
    n = ctypes.c_ulonglong(0)
    ok = ctypes.windll.kernel32.QueryProcessCycleTime(ctypes.c_void_p(int(p._handle)), ctypes.byref(n))
    return int(n.value) if ok else None


def read_count(path):
    """perf stat -x, output: the instructions line's first field (None: "<not counted>", "<not supported>")"""
    try:
        for line in open(path, errors='replace'):
            f = line.strip().split(',')
            if len(f) > 2 and f[2].startswith('instructions') and f[0].isdigit():
                return int(f[0])
    except OSError:
        pass
    return None


CYCLES = {}   # count_to -> the cycles of the last run (Windows)


def run(cmd, cwd, timeout, count_to=None, how=None):
    if count_to and how == 'perf':                     # counted: perf runs it (its own cost: a few ms)
        cmd = ['perf', 'stat', '-x,', '-e', 'instructions:u', '-o', count_to, '--'] + cmd
    t0 = time.perf_counter()
    p = subprocess.Popen(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, shell=isinstance(cmd, str))
    try:
        out, errb = p.communicate(timeout=timeout)
    except subprocess.TimeoutExpired:
        p.kill(); p.communicate()
        return None, b'', 'timeout'
    dt = time.perf_counter() - t0
    if count_to and how == 'cycles':
        CYCLES[count_to] = process_cycles(p)
    err = errb.decode(errors='replace').strip().splitlines()
    err = next((l for l in err if 'error' in l.lower()), err[0] if err and p.returncode else '')
    return dt, out.replace(b'\r\n', b'\n'), (err or ('exit %d' % p.returncode)) if p.returncode else None


def table(rows):
    """markdown, its columns right-aligned, as text and once rendered"""
    w = [max(3, max(len(r[i]) for r in rows)) for i in range(len(rows[0]))]
    line = lambda cells: '| ' + ' | '.join(c.rjust(n) for c, n in zip(cells, w)) + ' |'
    print('\n' + line(rows[0]) + '\n|' + '|'.join('-' * (n + 1) + ':' for n in w) + '|')
    for r in rows[1:]: print(line(r))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('dir', nargs='?', default=DEFAULT_DIR)
    ap.add_argument('--c2', default=find_tool('c2'))
    ap.add_argument('--c2m', default=find_tool('c2m'), help='path to c2m ("" to skip)')
    ap.add_argument('--cc', action='append', default=[],
                    help='NAME=COMMAND with {src} and {exe}, e.g. "gcc=gcc -O2 -o {exe} {src} -lm"')
    ap.add_argument('-k', dest='filter', default='')
    ap.add_argument('--repeat', type=int, default=1, help='best of N runs')
    ap.add_argument('--timeout', type=float, default=300)
    ap.add_argument('--counts', choices=('auto', 'perf', 'cycles', 'off'), default='auto',
                    help='a count per run, steadier than seconds: perf (instructions, Linux), cycles '
                         '(Windows), auto (whichever works here), off')
    a = ap.parse_args()
    how = None
    if a.counts in ('auto', 'perf') and perf_works(): how = 'perf'
    elif a.counts in ('auto', 'cycles') and cycles_work(): how = 'cycles'
    if a.counts == 'perf' and how != 'perf':
        sys.exit('perf stat cannot count instructions here (not installed, or /proc/sys/kernel/perf_event_paranoid)')
    if a.counts == 'cycles' and how != 'cycles':
        sys.exit('QueryProcessCycleTime is Windows only')
    counting = how is not None
    unit = 'cycles' if how == 'cycles' else 'instructions'
    if how == 'perf': print('instruction counts: perf stat -e instructions:u', flush=True)
    if how == 'cycles': print('cycle counts: QueryProcessCycleTime', flush=True)
    if not a.c2 or not os.path.exists(a.c2):                     # nothing to measure without it
        sys.exit('c2%s not found in %s: build it first (make)' % (EXE, ROOT))
    if not os.path.isdir(a.dir) and not a.filter:                 # make bench fib: a benchmark's name
        a.filter, a.dir = a.dir, DEFAULT_DIR
    a.dir = os.path.abspath(a.dir)
    if a.c2: a.c2 = os.path.abspath(a.c2)
    if a.c2m: a.c2m = os.path.abspath(a.c2m)

    pairs = any(f.endswith('.cpp') for f in os.listdir(a.dir))   # NAME.cpp for the --cc ones, the same in C² (NAME.c2) for c2
    ext = '.cpp' if pairs else '.c'
    names = sorted(f[:-len(ext)] for f in os.listdir(a.dir) if f.endswith(ext) and f[:-len(ext)] not in SKIP and a.filter in f)
    runners = []   # (label, kind, command)
    for spec in a.cc:                                  # the table's columns: cc | cc -O1 | cc -O2 | c2 | cc / c2
        label, _, cmd = spec.partition('=')
        runners.append((label, 'native', cmd))
    if a.c2m: runners.append(('c2m -eg', 'c2m', [a.c2m, '-I' + a.dir]))
    if a.c2: runners.append(('c2', 'jit', [a.c2]))
    if not runners:
        sys.exit('no compilers: build c2 first (make.bat) or pass --cc')

    tmp = tempfile.mkdtemp(prefix='c2-bench-')
    results = {}   # (bench, label) -> seconds or error string
    counts = {}    # (bench, label) -> instructions (the fewest of the runs)
    cfile = os.path.join(tmp, 'perf.txt')
    for i, b in enumerate(names):
        print('[%d/%d] %s %s' % (i + 1, len(names), b, ' '.join(bench_args(os.path.join(a.dir, b + '.arg')))), flush=True)
        src = os.path.join(a.dir, b + ext)
        args = bench_args(os.path.join(a.dir, b + '.arg'))
        expect = os.path.join(a.dir, b + '.expect')
        expect = open(expect, 'rb').read().replace(b'\r\n', b'\n') if os.path.exists(expect) else None
        for label, kind, cmd in runners:
            if kind == 'native':
                exe = os.path.join(tmp, b + EXE)
                build = cmd.format(src=src, exe=exe)
                _, _, err = run(build, tmp, a.timeout)   # (not counted)
                if err:
                    results[(b, label)] = 'build: ' + err
                    continue
                full = [exe] + args
            elif kind == 'c2m':
                full = cmd + [src, '-eg'] + args
            else:
                full = cmd + ([os.path.join(a.dir, b + '.c2'), '--'] if pairs else [src]) + args
            best, res = None, None
            for _ in range(a.repeat):
                dt, out, err = run(full, a.dir, a.timeout, cfile if counting else None, how)
                n = None if not counting or err else CYCLES.get(cfile) if how == 'cycles' else read_count(cfile)
                if n is not None and ((b, label) not in counts or n < counts[(b, label)]): counts[(b, label)] = n
                if err:
                    res = err
                    break
                if expect is not None and out != expect:
                    res = 'wrong output'
                    break
                best = dt if best is None or dt < best else best
            results[(b, label)] = res if res else best
            shown = '%.2fs' % best if not res else res
            if not res and (b, label) in counts: shown += '  %.3f G %s' % (counts[(b, label)] / 1e9, unit)
            print('    %-10s %s' % (label, shown), flush=True)

    labels = [r[0] for r in runners]
    natives = [i for i, r in enumerate(runners) if r[1] == 'native']
    ratio = 'c2' in labels and bool(natives)          # the best native compiler's time / c2's
    firsts = set(labels[i].split()[0] for i in natives)
    def best_native(vals, kind):                       # the fastest native result, if c2's and all are in
        got = [vals[i] for i in natives]
        c2 = vals[labels.index('c2')]
        if not isinstance(c2, kind) or not c2 or not all(isinstance(v, kind) for v in got): return None
        return min(got) / c2
    def row(name, vals):                               # seconds with "s", the fastest in bold, then the ratio
        nums = [v for v in vals if isinstance(v, float)]
        best = min(nums) if nums else None
        cells = [('**%.2fs**' if v == best else '%.2fs') % v if isinstance(v, float) else str(v)[:30] for v in vals]
        if ratio:
            r = best_native(vals, float)
            cells.append('%.2fx' % r if r else '')
        rows.append([name] + cells)
    head = labels + (['%s / c2' % (firsts.pop() if len(firsts) == 1 and len(natives) > 1 else
                                   labels[natives[0]] if len(natives) == 1 else 'best')] if ratio else [])
    rows = [['benchmark'] + head]
    totals = {l: 0.0 for l in labels}
    complete = {l: True for l in labels}
    for b in names:
        vals = []
        for l in labels:
            v = results.get((b, l))
            vals.append(v)
            if isinstance(v, float): totals[l] += v
            else: complete[l] = False
        row(b, vals)
    row('**%d benchmarks, total**' % len(names), [totals[l] if complete[l] else 'incomplete' for l in labels])
    table(rows)
    if counts:                                         # the same, in instructions (billions): steadier
        def crow(name, vals):
            nums = [v for v in vals if isinstance(v, int)]
            best = min(nums) if nums else None
            cells = [('**%.3f**' if v == best else '%.3f') % (v / 1e9) if isinstance(v, int) else '' for v in vals]
            if ratio:
                r = best_native(vals, int)
                cells.append('%.2fx' % r if r else '')
            rows.append([name] + cells)
        rows = [['benchmark (G %s)' % unit] + head]
        ctot = {l: 0 for l in labels}
        for b in names:
            vals = [counts.get((b, l)) if isinstance(results.get((b, l)), float) else None for l in labels]
            for l, v in zip(labels, vals):
                if isinstance(v, int): ctot[l] += v
                else: complete[l] = False
            crow(b, vals)
        crow('**%d benchmarks, total**' % len(names), [ctot[l] if complete[l] else None for l in labels])
        table(rows)
    with open(os.path.join(HERE, 'bench_results.csv'), 'w') as f:
        f.write('benchmark,' + ','.join(labels) + ''.join(',%s %s' % (l, unit) for l in labels if counts) + '\n')
        for b in names:
            f.write(b + ',' + ','.join(('%.3f' % results[(b, l)]) if isinstance(results.get((b, l)), float)
                                       else str(results.get((b, l))) for l in labels)
                    + ''.join(',%s' % counts.get((b, l), '') for l in labels if counts) + '\n')
    shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    main()
