#!/usr/bin/env python3
"""C² test runner.

    python test.py [--c2 PATH] [--modes api,text,interp,lazy,c] [--cc CMD] [-v] [-k FILTER] [DIR_OR_FILE...]

Each test is a .c file (C) or a .c2 file (C with the C² extensions).  Expected results, next to it (the convention of MIR's c-tests):
    t.c.expectrc  or  t.expectrc   expected exit code      (default 0)
    t.c.expect    or  t.expect     expected stdout          (optional)
    t.c.expecterr or  t.expecterr  lines that must appear, in order, in the compiler's messages
                                   (each a substring, e.g. ":3: error: ..."); when one of them is an
                                   error, the test is meant not to compile and nothing is run
    t.files                        the program's other files, one a line: c2 t.c a.c b.c
    t.skip, t.skip-windows...      not run (on that system); t.skip-interp, t.skip-debug...: not in that mode (each says why)
Every test is run once per mode: api (`c2 t.c`) and text (`c2 -T t.c`) by default; also
interp (`c2 -i t.c`), lazy (`c2 -lazy t.c`) and c (`c2 -C -b t.c`: one file, the runtime in it, compiled by --cc, and run).
"""
import argparse, glob, os, platform, re, subprocess, sys, tempfile, time
from progress import Progress
sys.dont_write_bytecode = True                         # (importing pkg_local, repl_tty, limits: no tests/__pycache__)

HERE = os.path.dirname(os.path.abspath(__file__))   # tests/
ROOT = os.path.dirname(HERE)                        # repo root (c2.exe)
TOUR = os.path.join(ROOT, 'tour')                   # tour/: suite c2-tour (each demo must run)
BOOKS = [(os.path.join(ROOT, 'docs', 'LANGUAGE.md'), 'example'),   # their examples: suite c2-book (each must print
         (os.path.join(ROOT, 'docs', 'QUICKREF.md'), 'quickref')]   # what it shows): the book, the quick reference
SUITE_ORDER = ['c2', 'c2-errors', 'c2-debug', 'c2-tour', 'c2-book', 'c2-abi', 'c2-reload',   # ours first, then the others
               'c2m', 'lacc', 'andrewchambers_c', '8cc', 'qcc', 'picoc', 'algo-c', 'rcc', 'tcc', 'cpp']

def suite_of(t, base):
    """the suite a test belongs to: its first directory below the path it was found from"""
    if os.path.abspath(base) == TOUR: return 'c2-tour'
    rel = os.path.relpath(t, base)
    parts = rel.replace('\\', '/').split('/')
    return parts[0] if len(parts) > 1 else os.path.basename(os.path.abspath(base))

def skipped(t):
    """a test whose first lines say `make test: skipped` (it needs a library, a display...), or with a
    NAME.skip file next to it (third-party tests we don't edit: the file says why); NAME.skip-macos,
    -windows, -linux: on that system only; NAME.skip-macos-x64, -linux-arm64...: and that processor only"""
    if os.path.exists(t + '.skip') or os.path.exists(os.path.splitext(t)[0] + '.skip'): return True
    osn = 'windows' if os.name == 'nt' else 'macos' if sys.platform == 'darwin' else 'linux'
    cpu = 'arm64' if platform.machine().lower() in ('arm64', 'aarch64') else 'x64'
    for on in (osn, osn + '-' + cpu):
        if os.path.exists(os.path.splitext(t)[0] + '.skip-' + on): return True
    try:
        with open(t, encoding='utf-8', errors='replace') as f: return any('make test: skipped' in f.readline() for _ in range(5))
    except OSError: return False

def book_tests(tmp, flt):
    """docs/LANGUAGE.md's examples as tests: each ```c block with a main() is a program (file blocks,
    `// file: NAME` first, are the files it imports), and the ```text block after "Output:" is what it
    must print; lines there like "example.c2:4: warning: ..." are compiler messages instead"""
    out = []
    for book, prefix in BOOKS:
        if os.path.exists(book): out += one_book(tmp, flt, book, prefix)
    return out


def one_book(tmp, flt, book, prefix):
    text = open(book, encoding='utf-8').read()
    out, files, n = [], {}, 0
    for m in re.finditer(r'```c\n(.*?)```\n(\nOutput:\n\n```text\n(.*?)```\n)?', text, re.S):
        code, shown = m.group(1), m.group(3)
        first = code.split('\n', 1)[0]
        fm = re.match(r'// file: (\S+)', first)
        if fm: files[fm.group(1)] = code.split('\n', 1)[1]; continue
        if shown is None: continue                       # not run (an excerpt)
        n += 1
        d = os.path.join(tmp, 'c2-book', '%s_%02d' % (prefix, n))
        for name, body in files.items():
            os.makedirs(os.path.dirname(os.path.join(d, name)), exist_ok=True)
            open(os.path.join(d, name), 'w', encoding='utf-8', newline='\n').write(body)
        os.makedirs(d, exist_ok=True)
        t = os.path.join(d, 'example.c2')
        open(t, 'w', encoding='utf-8', newline='\n').write(code)
        msgs = [l for l in shown.splitlines() if re.match(r'example\.c2:\d+: (warning|error)', l)]
        stdout = ''.join(l + '\n' for l in shown.splitlines() if l not in msgs)
        open(t + '.expect', 'w', encoding='utf-8', newline='\n').write(stdout)
        if msgs: open(t + '.expecterr', 'w', encoding='utf-8', newline='\n').write('\n'.join(msgs) + '\n')
        if not flt or flt in t or flt in 'c2-book': out.append(('c2-book', t))
    return out

def find_tests(paths, flt):
    out = []   # (suite, test)
    for p in paths:
        if os.path.isdir(p):
            for root, dirs, files in os.walk(p):
                if 'fuzz-failures' in dirs: dirs.remove('fuzz-failures')   # (tests/fuzz.py's findings)
                dirs[:] = [d for d in dirs if d not in ('benchmarks', 'benchmarks-cpp', 'c2-abi', 'c2-reload', 'inc')]   # bench.py; run_abi below; helpers
                out += [(suite_of(os.path.join(root, f), p), os.path.join(root, f))
                        for f in files if (f.endswith(('.c', '.c2', '.repl')) or (f.endswith('.md') and   # NAME.md: a literate program
                                                    os.path.basename(root) in ('c2', 'c2-errors'))) and not skipped(os.path.join(root, f))]
        else:
            out.append((os.path.basename(os.path.dirname(os.path.abspath(p))), p))
    return sorted(st for st in out if not flt or flt in st[1])

def expected(t):
    base = os.path.splitext(t)[0]
    rc, out = 0, None
    for c in (t + '.expectrc', base + '.expectrc'):
        if os.path.exists(c):
            w = open(c).read().split()[0]
            rc = 'crash' if w == 'crash' else int(w)        # crash: any failing exit (signals differ by OS)
            break
    for c in (t + '.expect', base + '.expect'):
        if os.path.exists(c):
            out = open(c, 'rb').read().replace(b'\r\n', b'\n')
            break
    return rc, out

def expected_err(t):
    base = os.path.splitext(t)[0]
    for c in (t + '.expecterr', base + '.expecterr'):
        if os.path.exists(c):
            return [l.rstrip('\r\n') for l in open(c, encoding='utf-8') if l.strip()]
    return None

def match_err(text, want):
    """None if every wanted line is a substring of a message line, in order; else why not"""
    lines, i = text.replace('\r\n', '\n').split('\n'), 0
    for w in want:
        while i < len(lines) and w not in lines[i]: i += 1
        if i == len(lines): return 'expected message missing: "%s"' % w
        i += 1
    return None

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('paths', nargs='*', default=[HERE, TOUR],
                    help='tests, folders, or suite names (c2, c2-errors, c2-abi, c2-reload, c2-debug, c2-tour, c2-book, lacc...)')
    ap.add_argument('--c2', default=os.path.join(ROOT, 'c2.exe' if os.name == 'nt' else 'c2'),
                    help='compiler to test (default: ../c2[.exe])')
    ap.add_argument('--modes', default='api,text,debug', help='api text interp lazy c debug safe det snap (debug: c2 -g, keeping a call stack; safe: c2 -gg, indexes checked; det: c2 -det; snap: c2 --twice, a host\'s second compile)')
    ap.add_argument('--timeout', type=float, default=30)
    ap.add_argument('--cc', default='cl /nologo /O1 /w /Fe{exe} {src}' if os.name == 'nt' else 'cc -O1 -fstrict-aliasing -w -o {exe} {src} -lm',
                    help='C compiler for the c mode: {src} and {exe} are replaced')
    ap.add_argument('--abi-cc', default='cl /nologo /O1 /DNDEBUG /MT /w /Fe{exe} {src}' if os.name == 'nt'
                    else 'cc -O1 -DNDEBUG %s-w -o {exe} {src} -lm -ldl -lpthread' % ('' if sys.platform == 'darwin' else '-fno-tree-sra -fsigned-char '),
                    help='C compiler for the abi host program: {src} and {exe} are replaced')
    ap.add_argument('--abi-lib-cc', default='cl /nologo /O1 /MT /LD /w /Fe{exe} {src}' if os.name == 'nt'
                    else 'cc -O1 -shared -fPIC -w -o {exe} {src}',
                    help='C compiler for the C2_load test library: {src} and {exe} are replaced')
    ap.add_argument('-k', dest='filter', default='')
    ap.add_argument('-v', action='store_true', help='(kept for old scripts: failures always say why now)')
    a = ap.parse_args()
    if os.name == 'nt':                    # crashing tests (c2-debug) exit at once: no Windows Error Reporting
        try:                               # (inherited by the programs started from here; c2 itself unchanged)
            import ctypes
            ctypes.windll.kernel32.SetErrorMode(0x0001 | 0x0002 | 0x8000)   # FAILCRITICALERRORS, NOGPFAULTERRORBOX, NOOPENFILEERRORBOX
        except Exception:
            pass
    if not os.path.exists(a.c2):                                 # nothing to test without it
        sys.exit('%s not found: build it first (make)' % a.c2)
    # `test.py c2 lacc` (or `make test c2`): a bare suite name means that folder of tests/
    want_book = a.paths == [HERE, TOUR] or any(p in ('book', 'c2-book') for p in a.paths)
    a.paths = [p for p in a.paths if p not in ('book', 'c2-book')]
    a.paths = [os.path.join(HERE, p) if os.path.isdir(os.path.join(HERE, p)) and not os.path.isdir(p)
               and not p.endswith(('.c', '.c2')) else p for p in a.paths]
    a.paths = [TOUR if p in ('tour', 'c2-tour') and not os.path.isdir(p) else p for p in a.paths]   # tour/: must run
    flags = {'api': [], 'text': ['-T'], 'interp': ['-i'], 'lazy': ['-lazy'], 'debug': ['-g'], 'safe': ['-gg'], 'det': ['-det'],
             'snap': ['--twice']}   # debug: c2 -g; safe: c2 -gg; det: c2 -det; snap: compiled twice, the second from the runtime's snapshot
    tmp = tempfile.mkdtemp(prefix='c2_c_')
    modes = ['debug' if m == 'g' else m for m in a.modes.split(',')]
    abi_dir, reload_dir = os.path.join(HERE, 'c2-abi'), os.path.join(HERE, 'c2-reload')
    host_dirs = (abi_dir, reload_dir)                         # host programs: run_abi / run_reload
    tests = find_tests([p for p in a.paths if os.path.abspath(p) not in host_dirs], a.filter)
    if want_book: tests += book_tests(tmp, a.filter)
    passed, failed, t0 = 0, [], time.time()
    suites = []
    for s, _ in tests:
        if s not in suites: suites.append(s)
    for name, d in (('c2-abi', abi_dir), ('c2-reload', reload_dir)):   # the host suites, when asked for
        if (not a.filter or a.filter in name) and os.path.isdir(d) and \
                any(os.path.abspath(p) in (HERE, d) for p in a.paths):
            suites.append(name)
    suites.sort(key=lambda s: (SUITE_ORDER.index(s) if s in SUITE_ORDER else len(SUITE_ORDER), s))
    for s in suites:
        sp, sf = passed, len(failed)
        if s in ('c2-abi', 'c2-reload'):                # abi.skip-macos, reload.skip-...: the suite, on that system
            host = os.path.join(HERE, s, 'abi.c' if s == 'c2-abi' else 'reload.c')
            if skipped(host):
                why = next((open(f).read().strip() for f in glob.glob(os.path.splitext(host)[0] + '.skip*')), '')
                print('%-18s skipped on this system: %s' % (s, why), flush=True)
                continue
        mine = [t for su, t in tests if su == s]
        per = 1 if s == 'cpp' else len(modes)
        if s == 'c2-abi':
            bar = Progress(s, 0)             # (one program: it says how many at its end)
            ok, n = run_abi(a, tmp, failed)
            passed += ok
            for _ in range(max(0, n - ok - (len(failed) - sf))):   # failed checks not itemised: count them anyway
                failed.append((abi_dir, 'c2-abi', 'failed'))
            bar.done(ok, n)
            continue
        if s == 'c2-reload':
            bar = Progress(s, 0)             # (one program: it says how many at its end)
            ok, n = run_reload(a, tmp, failed)
            passed += ok
            bar.done(ok, n)
            continue
        bar = Progress(s, len(mine) * per)
        for i, t in enumerate(mine):
            run_test(a, t, modes, flags, tmp, failed, lambda k: bar.show(i * per + k, len(failed) - sf))
        n_fail = len(failed) - sf
        n_total = len(mine) * per
        if s == 'c2' and os.name != 'nt' and not a.filter:   # the REPL at a terminal: its keys, history, prelude
            import repl_tty
            for name, ok, why in repl_tty.run(a.c2):
                n_total += 1
                if not ok: failed.append(('repl_tty.py', 'tty', name + ': ' + why)); n_fail += 1
        if s == 'c2' and not a.filter:                     # a lot of one thing: the compiler's tables grow
            import limits
            for name, ok, why in limits.run(a.c2):
                n_total += 1
                if not ok: failed.append(('limits.py', 'limits', name + ': ' + why)); n_fail += 1
        if s == 'c2' and not a.filter:                     # c2 --self-test: c2 and the C compiler agree (it prints both)
            r = subprocess.run([os.path.abspath(a.c2), '--self-test'], capture_output=True, text=True)
            n_total += 1
            if r.returncode != 0 or 'passed' not in r.stdout:
                failed.append(('--self-test', 'self-test', (r.stdout + r.stderr).strip())); n_fail += 1
            elif a.verbose if hasattr(a, 'verbose') else False: print(r.stdout.strip())
        if s == 'c2' and not a.filter:                     # c2 pkg, #import "https://...": a GitHub of files
            import pkg_local
            for name, ok, why in pkg_local.run(os.path.abspath(a.c2)):
                n_total += 1
                if not ok: failed.append(('pkg_local.py', 'pkg', name + ': ' + why)); n_fail += 1
        if s == 'c2-book':                                 # the same documents through c2 --each: its own
            for book, _ in BOOKS:                          # Markdown reading, block by block (JIT only)
                if not os.path.exists(book) or (a.filter and a.filter not in book and a.filter not in 'c2-book'): continue
                n_total += 1
                r = subprocess.run([a.c2, '--each', '-x', 'c2', book], capture_output=True, text=True,
                                   encoding='utf-8', errors='replace', timeout=600)
                if r.returncode != 0:                      # (what differs, then the count)
                    lines = [l for l in r.stderr.strip().splitlines() if l.strip()] or ['failed']
                    failed.append((book, '--each', '\n    '.join(lines[-12:]))); n_fail += 1
        passed = sp + n_total - n_fail
        bar.done(n_total - n_fail, n_total)
    total = passed + len(failed)
    for t, m, why in failed:
        print('FAIL [%s] %s: %s' % (m, t, why))
    print('\n%d/%d passed (%d%%) in %.1fs' % (passed, total, passed * 100 // max(total, 1), time.time() - t0))   # (rounded down: 100% only when all did)
    if len(a.paths) == 2 and a.paths[0] == HERE and not a.filter:   # the whole run: say how to narrow it
        print('one suite: make test SUITE (Linux/macOS: make test ARGS=SUITE), with SUITE one of %s;  '
              'one test: -k NAME' % ' '.join(SUITE_ORDER))
    return 1 if failed else 0

def run_cpp(a, t, more, want_out, want_err):
    """c2 -E, the file's own text (what c2 declares before it is under a <built-in> marker), spaces aside"""
    try:
        p = subprocess.run([a.c2, '-E'] + more + [os.path.basename(t)], cwd=os.path.dirname(t) or '.', capture_output=True, timeout=a.timeout)
    except subprocess.TimeoutExpired:
        return 'timeout'
    err = p.stderr.decode(errors='replace')
    if want_err is not None: return match_err(err, want_err)
    if p.returncode or ' error: ' in err: return (err.strip().split('\n') or ['exit code %d' % p.returncode])[0]
    own, on = [], False
    for l in p.stdout.decode(errors='replace').splitlines():
        m = re.match(r'# \d+ "(.*)"', l)
        if m: on = m.group(1) != '<built-in>'
        elif on: own.append(l)
    squeeze = lambda x: re.sub(r'\s+', '', x)
    got, want = squeeze(''.join(own)), squeeze((want_out or b'').decode(errors='replace'))
    if got == want: return None
    k = next(i for i in range(max(len(got), len(want))) if got[i:i+1] != want[i:i+1])
    return 'c2 -E differs: got "%s", expected "%s"' % (got[max(0, k-10):k+20], want[max(0, k-10):k+20])

def run_abi(a, tmp, failed):
    """tests/c2-abi: a host program built by the platform's C compiler (abi.c, embedding C²) calls
    scripts with structs of awkward sizes and is called back by them.  Built into .build/ when
    missing or older than its sources; returns (passed, total) or None when it cannot be built."""
    d = os.path.join(HERE, 'c2-abi')
    exe = os.path.join(ROOT, '.build', 'abi_host' + ('.exe' if os.name == 'nt' else ''))
    deps = [os.path.join(ROOT, 'c2.h')] + glob.glob(os.path.join(d, '*.[ch]')) \
         + glob.glob(os.path.join(ROOT, '3rd', '*.[ch]'))
    if not os.path.exists(exe) or os.path.getmtime(exe) < max(os.path.getmtime(p) for p in deps):
        os.makedirs(os.path.dirname(exe), exist_ok=True)
        src = ' '.join('"%s"' % p for p in [os.path.join(d, 'abi.c'), os.path.join(ROOT, '3rd', 'mir.c'),
                                              os.path.join(ROOT, '3rd', 'mir-gen.c')])
        print('%-18s(building the host: %s)' % ('c2-abi', a.abi_cc.split()[0]), flush=True)
        b = subprocess.run(a.abi_cc.format(exe='"%s"' % exe, src=src), shell=True, cwd=tmp, capture_output=True)
        if b.returncode != 0 or not os.path.exists(exe):
            msg = (b.stdout + b.stderr).decode(errors='replace').strip().split('\n')
            failed.append((os.path.join(d, 'abi.c'), 'c2-abi', 'build: ' + next((l for l in msg if 'error' in l), msg[0] if msg else '?')))
            return 0, 1
    # the C2_load test library: .build/abi_lib.dll / libabi_lib.so / libabi_lib.dylib
    ext = '.dll' if os.name == 'nt' else '.dylib' if sys.platform == 'darwin' else '.so'
    lib = os.path.join(ROOT, '.build', ('' if os.name == 'nt' else 'lib') + 'abi_lib' + ext)
    lsrc = os.path.join(d, 'abi_lib.c')
    if not os.path.exists(lib) or os.path.getmtime(lib) < os.path.getmtime(lsrc):
        b = subprocess.run(a.abi_lib_cc.format(exe='"%s"' % lib, src='"%s"' % lsrc), shell=True, cwd=tmp, capture_output=True)
        if b.returncode != 0 or not os.path.exists(lib):
            msg = (b.stdout + b.stderr).decode(errors='replace').strip().split('\n')
            failed.append((lsrc, 'c2-abi', 'build: ' + next((l for l in msg if 'error' in l), msg[0] if msg else '?')))
    extra = [os.path.join(d, 'abi_lib.h'), os.path.join(ROOT, '.build', 'abi_lib')] if os.path.exists(lib) else []
    p = subprocess.run([exe, os.path.join(d, 'abi_script.c')] + extra, cwd=ROOT, capture_output=True, timeout=a.timeout * 4)
    out = p.stdout.decode(errors='replace')
    m = re.search(r'abi: (\d+) checks, (\d+) failed', out)
    if not m:
        tail = (out + p.stderr.decode(errors='replace')).strip().splitlines()[-8:]   # (where it got to)
        failed.append((os.path.join(d, 'abi.c'), 'c2-abi', 'crashed (exit code %d)' % p.returncode + ''.join('\n    ' + l for l in tail)))
        return 0, 1
    total, bad = int(m.group(1)), int(m.group(2))
    for line in out.splitlines():
        if line.startswith('  '): failed.append((os.path.join(d, 'abi_script.c'), 'c2-abi', line.strip()))
    ok = run_aot(a, tmp, failed, deps)
    return total - bad + ok, total + 1

def run_aot(a, tmp, failed, deps):
    """one more c2-abi check: aot.c2 through `c2 -C`, and aot_other.c2 through `c2 -C -prefix other_`,
    linked together with C² as a library (aot_lib.c: c2.h defines c2_rt), must print aot.expect.  Built
    into .build/ when older than c2 or its sources."""
    d = os.path.join(HERE, 'c2-abi')
    script, want = os.path.join(d, 'aot.c2'), os.path.join(d, 'aot.expect')
    exe = os.path.join(ROOT, '.build', 'aot_host' + ('.exe' if os.name == 'nt' else ''))
    gen = os.path.join(ROOT, '.build', 'aot_c2.c')
    other, gen2 = os.path.join(d, 'aot_other.c2'), os.path.join(ROOT, '.build', 'aot_other_c2.c')
    deps = deps + [a.c2, script, other, os.path.join(d, 'aot_lib.c')]
    if not os.path.exists(exe) or os.path.getmtime(exe) < max(os.path.getmtime(p) for p in deps):
        g = subprocess.run([a.c2, '-C', script], capture_output=True, timeout=a.timeout)
        if g.returncode != 0:
            failed.append((script, 'c2-abi', 'c2 -C: ' + g.stderr.decode(errors='replace').strip().split('\n')[0]))
            return 0
        open(gen, 'wb').write(g.stdout)
        g = subprocess.run([a.c2, '-C', '-prefix', 'other_', other], capture_output=True, timeout=a.timeout)
        if g.returncode != 0:
            failed.append((other, 'c2-abi', 'c2 -C -prefix: ' + g.stderr.decode(errors='replace').strip().split('\n')[0]))
            return 0
        open(gen2, 'wb').write(g.stdout)
        src = ' '.join('"%s"' % p for p in [gen, gen2, os.path.join(d, 'aot_lib.c'), os.path.join(ROOT, '3rd', 'mir.c'),
                                              os.path.join(ROOT, '3rd', 'mir-gen.c')])
        print('%-18s(building the ahead-of-time program: %s)' % ('c2-abi', a.abi_cc.split()[0]), flush=True)
        b = subprocess.run(a.abi_cc.format(exe='"%s"' % exe, src=src), shell=True, cwd=tmp, capture_output=True)
        if b.returncode != 0 or not os.path.exists(exe):
            msg = (b.stdout + b.stderr).decode(errors='replace').strip().split('\n')
            failed.append((script, 'c2-abi', 'build: ' + next((l for l in msg if 'error' in l), msg[0] if msg else '?')))
            return 0
    p = subprocess.run([exe], cwd=ROOT, capture_output=True, timeout=a.timeout)
    out = p.stdout.replace(b'\r\n', b'\n').decode(errors='replace')
    if p.returncode != 0 or out != open(want, newline='').read().replace('\r\n', '\n'):
        failed.append((script, 'c2-abi', 'ahead of time: exit code %d, output %r' % (p.returncode, out[:80])))
        return 0
    return 1

def run_reload(a, tmp, failed):
    """tests/c2-reload: a host program (reload.c, embedding C²) that recompiles scripts while it runs.
    Built into .build/ like the abi host; returns (passed, total)."""
    d = os.path.join(HERE, 'c2-reload')
    exe = os.path.join(ROOT, '.build', 'reload_host' + ('.exe' if os.name == 'nt' else ''))
    deps = [os.path.join(ROOT, 'c2.h'), os.path.join(d, 'reload.c')] \
         + glob.glob(os.path.join(ROOT, '3rd', '*.[ch]'))
    if not os.path.exists(exe) or os.path.getmtime(exe) < max(os.path.getmtime(p) for p in deps):
        os.makedirs(os.path.dirname(exe), exist_ok=True)
        src = ' '.join('"%s"' % p for p in [os.path.join(d, 'reload.c'), os.path.join(ROOT, '3rd', 'mir.c'),
                                              os.path.join(ROOT, '3rd', 'mir-gen.c')])
        print('%-18s(building the host: %s)' % ('c2-reload', a.abi_cc.split()[0]), flush=True)
        b = subprocess.run(a.abi_cc.format(exe='"%s"' % exe, src=src), shell=True, cwd=tmp, capture_output=True)
        if b.returncode != 0 or not os.path.exists(exe):
            msg = (b.stdout + b.stderr).decode(errors='replace').strip().split('\n')
            failed.append((os.path.join(d, 'reload.c'), 'c2-reload', 'build: ' + next((l for l in msg if 'error' in l), msg[0] if msg else '?')))
            return 0, 1
    try:
        p = subprocess.run([exe], cwd=ROOT, capture_output=True, timeout=max(500, a.timeout * 8))   # (Windows: minutes)
    except subprocess.TimeoutExpired as e:          # hung: say in which section
        out = (e.stdout or b'').decode(errors='replace')
        at = re.findall(r'reload: at (.*)', out)
        failed.append((os.path.join(d, 'reload.c'), 'c2-reload', 'timed out after %ds, in %s' % (max(500, a.timeout * 8), at[-1] if at else 'the start')))
        return 0, 1
    out = p.stdout.decode(errors='replace')
    m = re.search(r'reload: (\d+) checks, (\d+) failed', out)
    if not m:
        where = re.search(r'reload: crashed .*', out)
        tail = (out + p.stderr.decode(errors='replace')).strip().splitlines()[-8:]   # (where it got to)
        failed.append((os.path.join(d, 'reload.c'), 'c2-reload', (where.group(0) if where else 'crashed (exit code %d)' % p.returncode)
                       + ''.join('\n    ' + l for l in tail)))
        for line in out.splitlines():
            if line.startswith('  '): failed.append((os.path.join(d, 'reload.c'), 'c2-reload', line.strip()))
        return 0, 1
    total, bad = int(m.group(1)), int(m.group(2))
    for line in out.splitlines():
        if line.startswith('  '): failed.append((os.path.join(d, 'reload.c'), 'c2-reload', line.strip()))
    return total - bad, total

SHAPE_LINE = re.compile(r'//\s*shape:\s*(.*)')
X64 = platform.machine().lower() in ('x86_64', 'amd64')
def mir_functions(text):
    """c2 -S's MIR text: each function's instructions (not its locals, labels or blank lines)"""
    funcs, cur = {}, None
    for line in text.splitlines():
        m = re.match(r'^(\S+): func\b', line)
        if m: cur = m.group(1); funcs[cur] = []; continue
        l = line.strip()
        if l == 'endfunc': cur = None; continue
        if cur is None or not l or l.startswith(('local ', '#')): continue   # (labels kept: loops)
        funcs[cur].append(l)
    return funcs

def check_shape(a, t, tflags, more, failed):
    """"// shape: ..." lines in a test: what its code must look like (c2 -S), once (not in each mode):
         fib under 40 instructions          its MIR instructions, fewer than 40
         sum calls __c2_cread_ at most 1 time   calls to that function in its code (not run: written)
         sum calls __c2_cread_ at least 2 times (the same: a check that must stay)
         sum doesn't call __c2_cread_
         sum has at most 0 alloca           instructions of that kind (alloca: a variable in memory)
         mmult's inner loop under 12 instructions   its smallest loop (a label to the last branch back to it)
         spin's inner loop has at least 6 instructions   (the same: what must stay in it)
       (`// shape (x86-64): ...`: only there)
       so a change that makes the code bigger or slower fails a test instead of passing unnoticed"""
    try:
        wants = [re.split(r'\s{2,}\(', m.group(1))[0].strip()   # (a note after it: two spaces, then '(')
                 for m in SHAPE_LINE.finditer(open(t, encoding='utf-8', errors='replace').read()
                                                      .replace('// shape (x86-64):', '// shape:' if X64 else '//'))]
    except OSError:
        return
    if not wants: return
    g = subprocess.run([a.c2, '-S'] + [f for f in tflags if f.startswith(('-I', '-D')) or f in ('-det', '-noruntime', '-g', '-gg')]
                       + [os.path.basename(t)] + more, cwd=os.path.dirname(t) or '.', capture_output=True, timeout=a.timeout)
    if g.returncode != 0:
        failed.append((t, 'shape', 'c2 -S: ' + g.stderr.decode(errors='replace').strip().split('\n')[0])); return
    funcs = mir_functions(g.stdout.decode(errors='replace'))
    size = lambda f: sum(1 for l in funcs[f] if not re.match(r'^L\d+:$', l))
    def inner_loop(f):                                 # (its smallest: a label, the last branch back to it)
        best = None
        for i, l in enumerate(funcs[f]):
            m_ = re.match(r'^(L\d+):$', l)
            if not m_: continue
            ends = [j for j in range(i + 1, len(funcs[f])) if re.match(r'^\w+\s+%s\b' % m_.group(1), funcs[f][j])]
            if ends:
                k_ = sum(1 for l2 in funcs[f][i:ends[-1] + 1] if not re.match(r'^L\d+:$', l2))
                best = k_ if best is None else min(best, k_)
        return best
    calls = lambda f, g_: sum(1 for l in funcs[f] if l.startswith('call') and re.search(r',\s*%s\b' % re.escape(g_), l))
    for w in wants:
        m = re.match(r'(\S+) under (\d+) instructions?$', w)
        ov = re.match(r'(\S+) over (\d+) instructions?$', w)
        n = re.match(r'(\S+) calls (\S+) at most (\d+) times?$', w)
        lo = re.match(r'(\S+) calls (\S+) at least (\d+) times?$', w)
        z = re.match(r"(\S+) doesn't call (\S+)$", w)
        h = re.match(r'(\S+) has at most (\d+) (\w+)$', w)
        hl = re.match(r'(\S+) has at least (\d+) (\w+)$', w)
        il = re.match(r"(\S+)'s inner loop under (\d+) instructions?$", w)
        ilo = re.match(r"(\S+)'s inner loop has at least (\d+) instructions?$", w)
        il = il or ilo
        f = (m or ov or n or lo or z or h or hl or il).group(1) if (m or ov or n or lo or z or h or hl or il) else None
        if f is None: failed.append((t, 'shape', 'unknown shape line: ' + w)); continue
        if f not in funcs: failed.append((t, 'shape', '%s: no function %s in c2 -S' % (w, f))); continue
        if m and size(f) >= int(m.group(2)):
            failed.append((t, 'shape', '%s: it has %d' % (w, size(f))))
        if ov and size(f) <= int(ov.group(2)):
            failed.append((t, 'shape', '%s: it has %d' % (w, size(f))))
        if il and (inner_loop(f) is None or (inner_loop(f) < int(il.group(2)) if ilo else inner_loop(f) >= int(il.group(2)))):
            failed.append((t, 'shape', '%s: it has %s' % (w, inner_loop(f) if inner_loop(f) is not None else 'no loop')))
        if n and calls(f, n.group(2)) > int(n.group(3)):
            failed.append((t, 'shape', '%s: it has %d' % (w, calls(f, n.group(2)))))
        if lo and calls(f, lo.group(2)) < int(lo.group(3)):
            failed.append((t, 'shape', '%s: it has %d' % (w, calls(f, lo.group(2)))))
        if z and calls(f, z.group(2)):
            failed.append((t, 'shape', '%s: it has %d' % (w, calls(f, z.group(2)))))
        if h:
            k = sum(1 for l in funcs[f] if l.split()[0] == h.group(3))
            if k > int(h.group(2)): failed.append((t, 'shape', '%s: it has %d' % (w, k)))
        if hl:
            k = sum(1 for l in funcs[f] if l.split()[0] == hl.group(3))
            if k < int(hl.group(2)): failed.append((t, 'shape', '%s: it has %d' % (w, k)))

def run_test(a, t, modes, flags, tmp, failed, step):
    """run one test in every mode; failures are appended to failed"""
    want_rc, want_out = expected(t)
    want_err = expected_err(t)
    try:                                               # "// flags: -g" on the first line: c2 runs with them
        first = open(t, encoding='utf-8', errors='replace').readline()
    except OSError:
        first = ''
    tflags = first.split('flags:', 1)[1].split() if first.startswith('// flags:') else []
    try:                                               # "c2 -C: skipped" (or -i) in the first 8 lines: not in the c mode
        head = open(t, encoding='utf-8', errors='replace').readlines()[:8]
        no_c = any('c2 -C: skipped' in l for l in head)
        no_i = any('c2 -i: skipped' in l for l in head)   # (not in the interp mode: past its limits)
        no_i = no_i or any(l.startswith('#include <threads.h>') for l in head)   # (-i interprets on one thread)
        no_i = no_i or os.path.exists(os.path.splitext(t)[0] + '.skip-interp')   # (a third-party test: a file says so)
    except OSError:
        no_c = no_i = False
    try:                                               # NAME.files: the program's other files, one a line
        more = open(os.path.splitext(t)[0] + '.files').read().split()   # (c2 main.c a.c b.c: tests we don't edit)
    except OSError:
        more = []
    must_fail = want_err is not None and any('error' in w for w in want_err)
    repl = t.endswith('.repl')                         # NAME.repl: typed at c2's prompt (c2 without a file)
    if not repl and not must_fail: check_shape(a, t, tflags, more, failed)   # "// shape: ..." lines: the code's
    if os.path.basename(os.path.dirname(os.path.abspath(t))) == 'cpp':   # tests/cpp: its text after c2 -E, once
        why = run_cpp(a, t, more, want_out, want_err)
        if why: failed.append((t, 'cpp', why))
        return
    for k, m in enumerate(modes):
        step(k)                                        # (how many of its modes are done)
        if repl and m in ('c', 'text'): continue        # (-T: the file's own path, no REPL)
        if m == 'interp' and no_i: continue
        if os.path.exists(os.path.splitext(t)[0] + '.skip-' + m): continue   # NAME.skip-debug...: not in that mode (it says why)
        if m == 'c' and (any(f.startswith('-g') for f in tflags) or '-sandbox' in tflags or no_c): continue   # (-g's call stack is the JIT's; c2 -C has #line;
                                                        #  -C output links through c2_rt, which isn't sandboxed)
        cmd = [a.c2] + flags.get(m, []) + [f for f in tflags if f not in flags.get(m, [])] + ([] if repl else [os.path.basename(t)] + more)
        compile_msgs = ''                              # c mode: what c2 -C said
        try:
            if m == 'c':                                   # translate to C, compile, run
                name = os.path.splitext(os.path.basename(t))[0].replace('-', '_')
                src = os.path.join(tmp, name + '_gen.c')
                exe = os.path.join(tmp, name + ('.exe' if os.name == 'nt' else ''))
                g = subprocess.run([a.c2, '-C', '-b'] + [f for f in tflags if f.startswith(('-I', '-D')) or f in ('-det', '-noruntime')] + [os.path.basename(t)] + more, cwd=os.path.dirname(t) or '.',
                                   capture_output=True, timeout=a.timeout)
                if must_fail or g.returncode != 0:
                    why = match_err(g.stderr.decode(errors='replace'), want_err) if want_err is not None else None
                    if g.returncode == 0 and must_fail: why = why or 'compiled, but errors were expected'
                    if want_err is None: why = 'c2 -C: ' + g.stderr.decode(errors='replace').strip().split('\n')[0]
                    if want_err is None and want_rc not in (0, 'crash') and want_out is None: why = None   # meant to be rejected
                    if why: failed.append((t, m, why))
                    continue
                compile_msgs = g.stderr.decode(errors='replace')
                open(src, 'wb').write(g.stdout)
                cc = subprocess.run(a.cc.format(src=src + ' -I"%s"' % os.path.join(ROOT, '3rd'), exe=exe),   # (minicoro.h)
                                   shell=True, cwd=tmp, capture_output=True)
                if cc.returncode != 0 or not os.path.exists(exe):
                    if want_err is None and want_rc not in (0, 'crash') and want_out is None: continue   # meant to be rejected (at link time)
                    msg = (cc.stdout + cc.stderr).decode(errors='replace').strip().split('\n')
                    failed.append((t, m, 'cc: ' + next((l for l in msg if 'error' in l), msg[0] if msg else '?')))
                    continue
                cmd = [exe]
            p = subprocess.run(cmd, cwd=os.path.dirname(t) or '.', capture_output=True, timeout=a.timeout * (4 if repl else 1),   # (each line compiles)
                               input=open(t, 'rb').read() if repl else None)
            rc = p.returncode & 0xFF                       # Windows exit codes are 32-bit
            out = p.stdout.replace(b'\r\n', b'\n')
            why = None
            errtext = compile_msgs + p.stderr.decode(errors='replace')
            errlines = [l for l in errtext.splitlines() if 'error' in l.replace(os.path.basename(t), '')]
            if want_err is not None:
                why = match_err(errtext, want_err)
            if why:
                pass
            elif repl:                                 # a session goes on after an error: its output too
                if rc != want_rc & 0xFF: why = 'exit code %d, expected %d' % (rc, want_rc)
                elif want_err is None and errlines: why = errlines[0]
                elif want_out is not None and out != want_out:
                    got_l, want_l = out.split(b'\n'), want_out.split(b'\n')
                    k = next((i for i in range(max(len(got_l), len(want_l)))
                              if (got_l[i] if i < len(got_l) else None) != (want_l[i] if i < len(want_l) else None)), 0)
                    show = lambda ls: ls[k].decode(errors='replace') if k < len(ls) else '<missing>'
                    why = 'stdout differs at line %d: got "%s", expected "%s"' % (k + 1, show(got_l), show(want_l))
            elif must_fail:
                if not errlines: why = 'compiled, but errors were expected'
            elif errlines and want_rc not in (0, 'crash') and rc != 0 and want_out is None:
                pass                                   # meant to be rejected (c2m: a .expectrc of 1, no .expect)
            elif errlines and want_rc != 'crash':      # (a crash report may say "error")
                why = errlines[0]
            elif want_rc == 'crash':
                if rc == 0: why = 'exited with 0, a crash was expected'
            elif rc != want_rc & 0xFF:
                why = 'exit code %d, expected %d' % (rc, want_rc)
            elif want_out is not None and out != want_out:
                got_l, want_l = out.split(b'\n'), want_out.split(b'\n')
                k = next((i for i in range(max(len(got_l), len(want_l)))
                          if (got_l[i] if i < len(got_l) else None) != (want_l[i] if i < len(want_l) else None)), 0)
                show = lambda ls: ls[k].decode(errors='replace').replace('\r', '\\r') if k < len(ls) else '<missing>'
                why = 'stdout differs at line %d: got "%s", expected "%s"' % (k + 1, show(got_l), show(want_l))
        except subprocess.TimeoutExpired:
            why = 'timeout'
        if why:
            failed.append((t, m, why))

if __name__ == '__main__':
    sys.exit(main())
