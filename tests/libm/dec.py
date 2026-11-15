# high-precision helpers (Decimal) for generating libm constants
from decimal import Decimal as D, getcontext
from fractions import Fraction as F
import math
getcontext().prec = 110

def pi_():
    def atan_inv(n):          # atan(1/n)
        x = D(1) / n; x2 = x * x; s = x; t = x; k = 1
        while True:
            t *= -x2; k += 2; d = t / k
            if abs(d) < D(10) ** -(getcontext().prec + 5): break
            s += d
        return s
    return 16 * atan_inv(5) - 4 * atan_inv(239)
PI = pi_()
LN2 = D(2).ln()
LN10 = D(10).ln()

def sin_(x):
    x = D(x); s = x; t = x; k = 1
    while True:
        t *= -x * x / ((k + 1) * (k + 2)); k += 2
        if abs(t) < D(10) ** -(getcontext().prec + 5): return s
        s += t
def cos_(x):
    x = D(x); s = D(1); t = D(1); k = 0
    while True:
        t *= -x * x / ((k + 1) * (k + 2)); k += 2
        if abs(t) < D(10) ** -(getcontext().prec + 5): return s
        s += t
def atan_(x):
    x = D(x)
    if x < 0: return -atan_(-x)
    if x > 1: return PI / 2 - atan_(1 / x)
    if x > D('0.5'): return PI / 4 + atan_((x - 1) / (x + 1))
    s = x; t = x; k = 1; x2 = x * x
    while True:
        t *= -x2; k += 2; d = t / k
        if abs(d) < D(10) ** -(getcontext().prec + 5): return s
        s += d

def dec_of(f): return D(F(f).numerator) / D(F(f).denominator)
def hx(f): return float(f).hex()
def hilo(v):
    h = float(v); l = float(v - dec_of(h)); return h, l
def trunc_bits(v, n):           # v truncated to n significant bits (an exact double)
    v = D(v)
    if v == 0: return 0.0
    e = math.floor(math.log2(abs(float(v))))
    scale = D(2) ** (n - 1 - e)
    m = int(v * scale)           # toward 0
    return float(F(m) / F(2) ** (n - 1 - e)) if n - 1 - e >= 0 else float(m * 2 ** (e - n + 1))
