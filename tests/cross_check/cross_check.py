#!/usr/bin/env python3
"""c2 -C's translations for the other OS, checked against that OS's own.  refs/ were written on Linux:
NAME.windows.ref with --target windows (a cross translation), NAME.linux.ref natively.  On Windows:
    python tests\\cross_check\\cross_check.py        (or tests\\cross_check\\cross_check.bat)
NAME.windows.ref is then compared with Windows' native translation (is Linux's cross one right?), and
NAME.linux.ref with Windows' --target linux (is Windows' cross one right?).  #line lines (paths) are left
out.  The refs follow the compiler: after a change to what -C writes, run on Linux
    python3 tests/cross_check/cross_check.py --update"""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
REFS = os.path.join(HERE, 'refs')
c2 = os.path.join(ROOT, 'c2.exe' if os.name == 'nt' else 'c2')
DEMOS = ['demo_01_no_includes', 'demo_09_characters', 'demo_36_strings', 'demo_45_serialization', 'demo_64_units']


def translate(name, target):
    p = subprocess.run([c2, '-C', '--target', target, os.path.join('tour', name + '.c2')], cwd=ROOT, capture_output=True)
    lines = [l for l in p.stdout.decode('utf-8', 'replace').replace('\r\n', '\n').split('\n') if not l.startswith('#line')]
    return p, lines


if '--update' in sys.argv:
    if os.name == 'nt':
        sys.exit('--update: on Linux (the refs are its translations)')
    os.makedirs(REFS, exist_ok=True)
    for name in DEMOS:
        for target in ('windows', 'linux', 'macos'):
            p, lines = translate(name, target)
            if p.returncode:
                sys.exit('%s --target %s: %s' % (name, target, p.stderr.decode(errors='replace')))
            open(os.path.join(REFS, '%s.%s.ref' % (name, target)), 'w', encoding='utf-8', newline='\n').write('\n'.join(lines))
    print('refs written: %d' % (3 * len(DEMOS)))
    sys.exit(0)

bad = 0
refs = sorted(os.listdir(REFS))
for ref in refs:
    name, target, _ = ref.rsplit('.', 2)
    p, got = translate(name, target)
    want = open(os.path.join(REFS, ref), encoding='utf-8').read().split('\n')
    if p.returncode or got != want:
        bad += 1
        i = next((k for k in range(min(len(got), len(want))) if got[k] != want[k]), min(len(got), len(want)))
        err = ': ' + p.stderr.decode(errors='replace').strip()[:200] if p.returncode else ''
        print('DIFFERENT %-40s line %d (of %d / %d)%s' % (ref, i + 1, len(got), len(want), err))
        if i < len(got): print('   here: ' + got[i][:150])
        if i < len(want): print('   ref:  ' + want[i][:150])
    else:
        print('same      %s' % ref)
print('%d of %d differ' % (bad, len(refs)))
sys.exit(1 if bad else 0)
