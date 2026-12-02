#!/usr/bin/env python3
"""The REPL at a terminal (a pseudo-terminal: Linux, macOS): its line editor's keys, the history file,
the prelude.  Run by tests/test.py with the c2 suite; alone: python tests/repl_tty.py [path/to/c2]."""
import os, re, select, sys, tempfile, time

CHECKS = [   # (name, keys typed, what the output must then show)
    ('ctrl-a/e', b'int x = 4;\r2 * x\x01(\x05)\r', '\n8\n'),
    ('unknown escape dropped', b'x + 1\x1b[15~0\r', '\n14\n'),
    ('history up', b'\x1b[A\x1b[A\r', '\n8\n'),
    ('prelude', b'dbg(TWICE(x));\r', '[dbg 8]'),
    ('ctrl-b, ctrl-k', b'1 + 2 + 37\x02\x0b\r', '\n6\n'),
    ('ctrl-w, ctrl-y', b'5 * 7\x17\x19\r', '\n35\n'),
    ('alt-b, delete', b'xy\x1bb\x1b[3~\r', 'undeclared identifier \'y\''),
    ('ctrl-c drops the line', b'(1 +\r\x032 * 21\r', '\n42\n'),
    ('ctrl-t, left, utf-8', 'puts("añb")\x1b[D\x1b[D\x1b[D\x14\x05;\r'.encode(), 'abñ'),
]


def run(c2):
    """[(name, ok, why)]"""
    import pty
    home = tempfile.mkdtemp(prefix='c2-tty-')
    os.makedirs(os.path.join(home, '.config', 'c2'))
    open(os.path.join(home, '.config', 'c2', 'prelude.c2'), 'w').write(   # (the runtime's string: imported after it)
        '[[export]] void dbg(int x) { string s = f"[dbg {x}]"; puts(s.data()); }\n#define TWICE(x) ((x) * 2)\n#export TWICE\n')
    env = dict(os.environ, HOME=home, USERPROFILE=home, TERM='xterm')
    env.pop('XDG_CONFIG_HOME', None); env.pop('XDG_STATE_HOME', None)   # (~/.config/c2, ~/.local/state/c2)
    pid, fd = pty.fork()
    if pid == 0:
        os.execve(c2, [c2], env)
    out = [b'']

    def read(until, t=10.0):
        end = time.time() + t
        while time.time() < end:
            plain = re.sub(r'\x1b\[[0-9;]*[A-Za-z]|\r', '', out[0].decode('utf-8', 'replace'))
            if until(plain): return plain
            r, _, _ = select.select([fd], [], [], 0.05)
            if r:
                try: out[0] += os.read(fd, 65536)
                except OSError: break
        return re.sub(r'\x1b\[[0-9;]*[A-Za-z]|\r', '', out[0].decode('utf-8', 'replace'))

    res = []
    read(lambda s: s.endswith('> '))
    for name, keys, want in CHECKS:
        mark = len(out[0])
        os.write(fd, keys)
        got = read(lambda s: want in s[len(re.sub(r'\x1b\[[0-9;]*[A-Za-z]|\r', '', out[0][:mark].decode('utf-8', 'replace'))):]
                   and s.endswith('> '))
        seen = got[len(re.sub(r'\x1b\[[0-9;]*[A-Za-z]|\r', '', out[0][:mark].decode('utf-8', 'replace'))):]
        res.append((name, want in seen, 'wanted %r, got %r' % (want, seen[-200:])))
    os.write(fd, b'\x04')
    read(lambda s: False, 2.0)
    try: os.waitpid(pid, 0)
    except ChildProcessError: pass
    hist = os.path.join(home, '.local', 'state', 'c2', 'history')
    h = open(hist).read() if os.path.exists(hist) else ''
    res.append(('history file', '2 * 21' in h and '(2 * x)' in h, 'history: %r' % h[-200:]))
    return res


if __name__ == '__main__':
    here = os.path.dirname(os.path.abspath(__file__))
    r = run(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(here), 'c2'))
    for name, ok, why in r: print('%-24s %s' % (name, 'ok' if ok else 'FAIL: ' + why))
    sys.exit(0 if all(ok for _, ok, _ in r) else 1)
