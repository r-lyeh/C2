"""One line for a suite that is running, written over once a second:  c2                 42%  386/919
Only at a terminal: a log (CI, `> file`) gets each suite's last line, as before."""
import sys, time

class Progress:
    def __init__(self, name, total):
        self.name, self.total, self.last, self.live = name, total, 0, sys.stdout.isatty()
        self.start = time.time()
        if total: self.show(0)
    def show(self, done, failed=0):
        """done: how many so far; written at most once a second"""
        now = time.time()
        if not self.live or now - self.last < 1: return
        self.last = now
        pct = min(99, done * 100 // max(self.total, 1))   # (100% when it's over)
        print('\r%-18s%3d%% %4d/%-4d%s' % (self.name, pct, done, self.total, '  %d failed' % failed if failed else ''), end='', flush=True)
    def done(self, passed, total):
        """the suite's line, for good"""
        print('%s%-18s%3d%% %4d/%-4d passed  %5.1fs%s' % ('\r' if self.live else '', self.name, passed * 100 // max(total, 1), passed, total,
                                                         time.time() - self.start, '     ' if self.live else ''), flush=True)
