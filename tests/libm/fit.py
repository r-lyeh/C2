import os, sys
import sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dec import *
from decimal import localcontext
from fractions import Fraction as Fr
import math
getcontext().prec = 70

def cos_big(x):
    x = D(x); n = (x / (2 * PI)).to_integral_value(); return cos_(x - n * 2 * PI)

def cheb_power(f, a, b, n):
    """power-series coefficients (in u = x - mid) of the degree n-1 Chebyshev interpolant of f on [a, b]"""
    a, b = D(a), D(b); mid, half = (a + b) / 2, (b - a) / 2
    nodes = [cos_big(PI * (D(k) + D('0.5')) / n) for k in range(n)]
    fv = [f(mid + half * t) for t in nodes]
    c = []
    for j in range(n):
        s = sum(fv[k] * cos_big(PI * j * (D(k) + D('0.5')) / n) for k in range(n)) * 2 / n
        c.append(s / 2 if j == 0 else s)
    # T_j(t) in powers of t
    T = [[D(1)], [D(0), D(1)]]
    for j in range(2, n): T.append([(2 * (T[j-1][i-1] if i >= 1 else 0)) - (T[j-2][i] if i < len(T[j-2]) else 0) for i in range(j + 1)])
    p = [D(0)] * n
    for j in range(n):
        for i, v in enumerate(T[j]): p[i] += c[j] * v
    cf = [float(p[i] / half ** i) for i in range(n)]
    h0, l0 = hilo(p[0]); cf[0] = (h0, l0)                # the constant as a double-double
    return cf, mid

def check(f, coeffs, mid, a, b, m=400, rel=True):
    worst = 0
    for k in range(m + 1):
        x = D(a) + (D(b) - D(a)) * k / m
        u = x - mid; v = D(0)
        for cf in reversed(coeffs): v = v * u + (dec_of(cf[0]) + dec_of(cf[1]) if isinstance(cf, tuple) else dec_of(cf))
        t = f(x)
        e = abs(v - t) / (abs(t) if rel else 1)
        worst = max(worst, e)
    return float(worst)

def fit(f, a, b, target=2.0 ** -60, nmax=40, rel=True):
    for n in range(6, nmax + 1):
        cf, mid = cheb_power(f, a, b, n)
        e = check(f, cf, mid, a, b, 150, rel)
        if e < target:
            e = check(f, cf, mid, a, b, 600, rel)
            if e < target: return cf, mid, n, e
    raise Exception('no fit on [%s, %s]: %g' % (a, b, e))

def horner(cf, var='u'):                 # c0 hi + (u * (...) + c0 lo)
    expr = cf[-1].hex()
    for c in reversed(cf[1:-1]): expr = '%s + %s * (%s)' % (c.hex(), var, expr)
    return '%s + (%s * (%s) + %s)' % (cf[0][0].hex(), var, expr, cf[0][1].hex())

# ---- references ----
SQRTPI = PI.sqrt()
def erf_series(x):                   # 2/sqrt(pi) e^{-x^2} sum 2^n x^(2n+1)/(2n+1)!!
    x = D(x); t = x; s = x; n = 0; x2 = x * x
    while True:
        n += 1; t = t * 2 * x2 / (2 * n + 1); s += t
        if t < s * D(10) ** -(getcontext().prec + 3): break
    return 2 / pi_().sqrt() * (-x2).exp() * s
def erfc_G(x):                       # erfc(x) e^{x^2}
    x = D(x)
    with localcontext() as c:
        c.prec = 70 + int(float(x * x) / 2.3) + 5
        e = 1 - erf_series(x)
        r = e * (x * x).exp()
    return +r

def bernoulli(nmax):
    A = [0] * (nmax + 1); B = []
    for m in range(nmax + 1):
        A[m] = Fr(1, m + 1)
        for j in range(m, 0, -1): A[j - 1] = j * (A[j - 1] - A[j])
        B.append(A[0])
    return B                          # B[1] = +1/2 convention, unused
BN = bernoulli(70)
LN2PI_2 = (2 * PI).ln() / 2
def lgamma_pos(x):                   # x > 0
    x = D(x); N = 60; acc = D(0)
    while x < N: acc += x.ln(); x += 1
    s = (x - D('0.5')) * x.ln() - x + LN2PI_2
    for k in range(1, 30):
        b = BN[2 * k]; s += D(b.numerator) / D(b.denominator) / (2 * k * (2 * k - 1) * x ** (2 * k - 1))
    return s - acc
def gamma_pos(x): return lgamma_pos(x).exp()

if __name__ == '__main__':
    import sys
    what = sys.argv[1]
    if what == 'G':
        H = lambda sv: erfc_G(1 / D(sv)) / D(sv)
        cf, mid, n, e = fit(H, 1 / 27.5, 0.1, 2.0 ** -55)
        print('H', n, e, file=sys.stderr)
        print('    H(s), s = 1/x: double u = s - %s; return %s;' % (float(mid).hex(), horner(cf)))
        for a, b in []:
            cf, mid, n, e = fit(erfc_G, a, b, 2.0 ** -55)
            print(a, b, n, e, file=sys.stderr)
            print('    if (x < %r) { double u = x - %s; return %s; }' % (b, float(mid).hex(), horner(cf)))
    if what == 'gamma':
        cf, mid, n, e = fit(lambda t: gamma_pos(1 + t), 0, 1, 2.0 ** -56)
        print(n, e, file=sys.stderr)
        print('G1  u = t - %s: %s' % (float(mid).hex(), horner(cf)))
    if what == 'lgamma':
        def F(t):
            t = D(t)
            if abs(t) < D('1e-30') or abs(t - 1) < D('1e-30'):
                # limits: d/dt lgamma(1+t) at 0 = -euler; at 1: 1 - euler
                with localcontext() as c:
                    c.prec = 90; h = D('1e-40'); return (lgamma_pos(1 + t + h) - lgamma_pos(1 + t - h)) / (2 * h) / (2 * t - 1)
            return lgamma_pos(1 + t) / (t * (t - 1))
        cf, mid, n, e = fit(F, 0, 1, 2.0 ** -56)
        print(n, e, file=sys.stderr)
        print('L1  u = t - %s: %s' % (float(mid).hex(), horner(cf)))
