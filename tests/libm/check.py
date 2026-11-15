import os, sys
import sys, random, subprocess, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dec import *
from decimal import localcontext
getcontext().prec = 60
with localcontext() as _c:
    _c.prec = 420; BIGPI = pi_()
def red(x):
    with localcontext() as c:
        c.prec = 420; X = dec_of(x); P = BIGPI; n = (X / (2 * P)).to_integral_value(); return +(X - n * 2 * P)

def T(name, x, y=None):
    X = dec_of(x)
    if name == 'exp': return X.exp()
    if name == 'exp2': return (X * LN2).exp()
    if name == 'expm1': return X.exp() - 1 if abs(X) > D('1e-5') else X + X*X/2 + X**3/6 + X**4/24
    if name == 'log': return X.ln()
    if name == 'log2': return X.ln() / LN2
    if name == 'log10': return X.ln() / LN10
    if name == 'log1p': return (1 + X).ln()
    if name == 'sin': return sin_(red(x))
    if name == 'cos': return cos_(red(x))
    if name == 'tan': r = red(x); return sin_(r) / cos_(r)
    if name == 'atan': return atan_(X)
    if name == 'asin': return atan_(X / (1 - X * X).sqrt()) if abs(X) < 1 else PI / 2 * (1 if X > 0 else -1)
    if name == 'acos': return PI / 2 - (atan_(X / (1 - X * X).sqrt()) if abs(X) < 1 else PI / 2 * (1 if X > 0 else -1))
    if name == 'sinh': return (X.exp() - (-X).exp()) / 2
    if name == 'cosh': return (X.exp() + (-X).exp()) / 2
    if name == 'tanh': e = (2 * X).exp(); return (e - 1) / (e + 1)
    if name == 'asinh': return (X + (X * X + 1).sqrt()).ln() if X > 0 else -((-X + (X * X + 1).sqrt()).ln())
    if name == 'acosh': return (X + (X * X - 1).sqrt()).ln()
    if name == 'atanh': return ((1 + X) / (1 - X)).ln() / 2
    if name == 'cbrt': return (abs(X).ln() / 3).exp() * (1 if X > 0 else -1)
    if name == 'pow': return (dec_of(y) * X.ln()).exp()
    if name == 'hypot': return (X * X + dec_of(y) * dec_of(y)).sqrt()
    if name == 'atan2':
        Y = dec_of(y); a = atan_(X / Y) if Y != 0 else PI / 2 * (1 if X > 0 else -1)
        return a if Y > 0 else (a + PI if X >= 0 else a - PI)
    if name in ('erf', 'erfc', 'tgamma', 'lgamma'):
        from fit import erf_series, lgamma_pos, erfc_G
        if name == 'erf': return erf_series(abs(X)) * (1 if X > 0 else -1)
        if name == 'erfc': return erfc_G(X) * (-(X * X)).exp() if X > 0 else 2 - erfc_G(-X) * (-(X * X)).exp()
        if name == 'lgamma':
            if X > 0: return lgamma_pos(X)
            n = X.to_integral_value(); return (PI / abs(sin_(PI * (X - n)))).ln() - lgamma_pos(1 - X)
        if name == 'tgamma':
            if X > 0: return lgamma_pos(X).exp()
            n = (X).to_integral_value(); s = sin_(PI * (X - n)) * (-1 if int(n) % 2 else 1)
            return PI / (s * lgamma_pos(1 - X).exp())
def ulp_err(got, true):
    t = float(true)
    if t == 0: return 0.0
    e = math.frexp(t)[1]; u = 2.0 ** max(e - 53, -1074)
    return float(abs(dec_of(got) - true) / dec_of(u))
def run(name, gen, n=3000):
    random.seed(1)
    xs = [gen() for _ in range(n)]
    inp = '\n'.join('%s %s' % (name, x.hex()) if not isinstance(x, tuple) else '%s %s %s' % (name, x[0].hex(), x[1].hex()) for x in xs)
    out = subprocess.run([os.path.join(os.path.dirname(os.path.abspath(__file__)), 'dump')], input=inp.encode(), capture_output=True).stdout.decode().split()
    worst = (0, None)
    for x, o in zip(xs, out):
        g = float.fromhex(o)
        if math.isinf(g) or math.isnan(g): continue
        tv = T(name, x[0], x[1]) if isinstance(x, tuple) else T(name, x)
        u = ulp_err(g, tv)
        if u > worst[0]: worst = (u, x)
    print('%-6s max %.3f ulp at %s' % (name, worst[0], worst[1]))
U = random.uniform
lg = lambda a, b: lambda: math.exp(U(math.log(a), math.log(b)))
for name, g in [('hypot', lambda: (U(-10, 10), U(-10, 10))), ('hypot', lambda: (lg(1e-300, 1e300)(), lg(1e-300, 1e300)())), ('atan2', lambda: (U(-10, 10), U(-10, 10))),
                ('erf', lambda: U(-6, 6)), ('erf', lambda: U(-0.75, 0.75)), ('erfc', lambda: U(-3, 27)), ('erfc', lambda: U(0.7, 6)),
                ('tgamma', lambda: U(0, 12)), ('tgamma', lambda: U(12, 171)), ('tgamma', lambda: U(-20, 0)), ('lgamma', lambda: U(0, 12)), ('lgamma', lambda: U(12, 1e4)), ('lgamma', lambda: U(-20, 0)),
                ('exp', lambda: U(-700, 700)), ('exp', lambda: U(-1, 1)), ('exp2', lambda: U(-2, 2)), ('expm1', lambda: U(-1, 1)), ('expm1', lambda: U(-40, 40)),
                ('log', lambda: U(0.5, 2)), ('log', lg(1e-300, 1e300)), ('log2', lambda: U(0.5, 2)), ('log10', lambda: U(0.5, 2)), ('log1p', lambda: U(-0.9, 1)),
                ('sin', lambda: U(-10, 10)), ('sin', lg(1e6, 1e200)), ('cos', lambda: U(-10, 10)), ('tan', lambda: U(-10, 10)),
                ('atan', lambda: U(-3, 3)), ('asin', lambda: U(-1, 1)), ('acos', lambda: U(-1, 1)),
                ('sinh', lambda: U(-5, 5)), ('cosh', lambda: U(-5, 5)), ('tanh', lambda: U(-3, 3)), ('asinh', lambda: U(-5, 5)), ('acosh', lambda: U(1, 5)), ('atanh', lambda: U(-1, 1)),
                ('cbrt', lambda: U(-100, 100)), ('pow', lambda: (U(0, 3), U(-50, 50))), ('pow', lambda: (U(0.99, 1.01), U(-1e5, 1e5)))]:
    if len(sys.argv) > 1 and name not in sys.argv[1:]: continue
    run(name, g)
