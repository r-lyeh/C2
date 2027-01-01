#!/usr/bin/env python3
"""Tests through WebAssembly: `c2 -C -b --target wasm`, emscripten, node; the output against NAME.expect.

    python tests/wasm.py [files or folders...]      (default: tests/c2)
    EMCC=/path/emcc NODE=/path/node python tests/wasm.py --keep out tests/c2/map_keys.c2

A test whose exit code should be other than 0, or without a .expect, is left out, and so is what WebAssembly built
this way has no answer for (SKIP, below).  Needs emscripten (-sMEMORY64=1: 64-bit pointers,
Node 24; with an older Node, 2: the same, in a module that any runs).
"""
import argparse, concurrent.futures, os, re, shlex, subprocess, sys, tempfile
from progress import Progress
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
SKIP = {                                               # (by the name before the extension)
    'threads': 'threads', 'thread_left': 'threads', 'rpmalloc': 'threads', 'thread_closure': 'threads', 'allocator_threads': 'threads', 'allocator_first_thread': 'threads', 'threads_rt': 'threads', 'thread_stack': 'threads', 'big_frames': 'threads',
    'rt_coro': 'coroutines (-sASYNCIFY)', 'coro_closure': 'coroutines (-sASYNCIFY)', 'yield': 'coroutines (-sASYNCIFY)', 'yield_functions': 'coroutines (-sASYNCIFY)', 'yield_loops': 'coroutines (-sASYNCIFY)', 'yield_left': 'coroutines (-sASYNCIFY)', 'yield_module': 'coroutines (-sASYNCIFY)',
     'rt_try': 'coroutines (-sASYNCIFY)',
    'sandbox': 'dlopen', 'os_names': 'system()', 'volatile': 'signals',
    'utf8_paths': 'files next to it', 'defer': 'files next to it', 'os_names_headers': "Linux's own headers", 'gnu_pthread': "Linux's own headers", 'system_file_type': "Linux's own headers",
    'stdio_posix': "Linux's own headers, popen", 'win_io': "Linux's own headers",
    'sqrt_insn': 'errno from sqrt', 'uchar': "musl's locale", 'aliases': "Linux's sizes", 'hooks': 'the compiler, by a host'}
OLD = {'doc': 'strtod', 'packed_c2': 'strtod', 'json5_save': 'strtod', 'load': 'strtod', 'metadata': 'strtod',    # emscripten 3.1.6 only: long double
       'allocators_tlsf': 'memory', 'pointer_loops': '-0'}                                  # broken, x < 0 ? 0 : x loses a -0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('tests', nargs='*', default=[os.path.join(HERE, 'c2')])
    ap.add_argument('--emcc', default=os.environ.get('EMCC', 'emcc'))
    ap.add_argument('--node', default=os.environ.get('NODE', 'node'))
    ap.add_argument('--c2', default=os.path.join(ROOT, 'c2' + ('.exe' if os.name == 'nt' else '')))
    ap.add_argument('--jobs', type=int, default=os.cpu_count() or 1)
    ap.add_argument('--keep', metavar='DIR', help='leave the C, the JavaScript and the module there')
    a = ap.parse_args()
    emcc = shlex.split(a.emcc); node = shlex.split(a.node)
    try: version = re.search(r'\d+\.\d+\.\d+', subprocess.run(emcc + ['--version'], capture_output=True, text=True).stdout).group(0)
    except (OSError, AttributeError): sys.exit('wasm.py: no emscripten: install it, or EMCC=/path/to/emcc')
    try: major = int(subprocess.run(node + ['-p', 'process.versions.node'], capture_output=True, text=True).stdout.split('.')[0])
    except (OSError, ValueError): sys.exit('wasm.py: no Node: install it, or NODE=/path/to/node')
    old = version == '3.1.6'; bits = 1 if old or major >= 24 else 2   # (3.1.6's modules: Node 22 has a flag, wasm_ci.sh)
    skip = dict(SKIP, **(OLD if old else {}))
    files = []
    for t in a.tests:
        if os.path.isdir(t): files += [os.path.join(t, f) for f in sorted(os.listdir(t)) if f.endswith(('.c', '.c2'))]
        else: files.append(t)
    out = a.keep or tempfile.mkdtemp(prefix='c2wasm')
    os.makedirs(out, exist_ok=True)

    def one(path):
        base, name = os.path.splitext(path)[0], os.path.basename(path)
        rc = base + '.expectrc'
        if not os.path.exists(base + '.expect') or (os.path.exists(rc) and open(rc).read().strip() != '0'): return None
        if os.path.splitext(name)[0] in skip and len(files) > 1: return None
        text = open(path, encoding='utf-8', errors='replace').read(4096)
        if 'c2 -C: skipped' in text and len(files) > 1: return None       # (it embeds c2, or can't be C)
        first = text.split('\n', 1)[0]
        flags = shlex.split(first.split('flags:', 1)[1]) if first.startswith('// flags:') else []
        c = os.path.join(out, name.replace('.', '_'))
        more = open(base + '.files').read().split() if os.path.exists(base + '.files') else []   # the program's other files
        r = subprocess.run([os.path.abspath(a.c2), '-C', '-b', '--target', 'wasm'] + flags + [name] + more, cwd=os.path.dirname(path) or '.', capture_output=True)
        if r.returncode: return name, 'c2 -C: ' + r.stderr.decode('utf-8', 'replace').strip().split('\n')[0]
        text = r.stdout.decode('utf-8')
        if old:                                        # (it doesn't find a main with arguments)
            m = re.search(r'^int main\(int argc, char \*\*argv(, char \*\*env)?\) \{', text, re.M)
            if m: text = text[:m.start()] + text[m.start():].replace('int main(', 'int main_(', 1) + '\nint main(void) { char *v[] = {"prog", 0}; return main_(1, v%s); }\n' % (', v + 1' if m.group(1) else '')
        open(c + '.c', 'w', encoding='utf-8', newline='\n').write(text)
        r = subprocess.run(emcc + ['-O1', '-w', '-sMEMORY64=%d' % bits, '-sEXIT_RUNTIME=1', '-sALLOW_MEMORY_GROWTH=1', '-sINITIAL_MEMORY=64MB', '-sFORCE_FILESYSTEM=1',
                                   '-sTOTAL_STACK=16MB' if old else '-sSTACK_SIZE=16MB', '-I' + os.path.join(ROOT, '3rd')]
                           + (['--js-library', os.path.join(HERE, 'wasm_emscripten_3_1_6.js')] if old else []) + [c + '.c', '-o', c + '.js'], capture_output=True)
        if r.returncode: return name, 'emcc: ' + ([l for l in r.stderr.decode('utf-8', 'replace').split('\n') if 'error' in l] or ['?'])[0]
        try: r = subprocess.run(node + [c + '.js'], capture_output=True, timeout=120)
        except subprocess.TimeoutExpired: return name, 'timeout'
        got, want = (x.replace(b'\r', b'').decode('utf-8', 'replace').rstrip().split('\n') for x in (r.stdout, open(base + '.expect', 'rb').read()))
        if got == want: return name, None
        k = next((k for k in range(max(len(got), len(want))) if got[k:k + 1] != want[k:k + 1]), 0)
        err = r.stderr.decode('utf-8', 'replace').strip().split('\n')[0]
        return name, 'line %d: %r, expected %r%s' % (k + 1, ''.join(got[k:k + 1])[:60], ''.join(want[k:k + 1])[:60], err and ' (%s)' % err[:100])

    n = bad = 0
    bar = Progress('wasm', len(files))
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for i, r in enumerate(ex.map(one, files)):
            bar.show(i + 1, bad)
            if not r: continue
            n += 1
            if r[1]: bad += 1; print('%sFAIL %s: %s' % (('\r' if bar.live else '',) + r), flush=True)
    if bar.live: print('\r', end='')
    print('emscripten %s, MEMORY64=%d, Node %d: %d/%d passed' % (version, bits, major, n - bad, n))
    return bad != 0


if __name__ == '__main__': sys.exit(main())
