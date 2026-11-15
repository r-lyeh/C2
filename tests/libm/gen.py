import os, sys
# generates the tables and constants of runtime/libm.c2 (python3 gen.py > tables.inc)
import sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dec import *

out = []
def arr(name, vals, per=3):
    out.append('static const double %s[%d] = {' % (name, len(vals)))
    for i in range(0, len(vals), per):
        out.append('    ' + ', '.join(hx(v) for v in vals[i:i + per]) + ',')
    out.append('};')
def const(name, v): out.append('#define %s %s' % (name, hx(v)))

# exp: 2^(j/128) = T[2j] + T[2j+1]
T = []
for j in range(128):
    h, l = hilo((LN2 * j / 128).exp()); T += [h, l]
arr('__libm_exp_tab', T, 2)
const('__LIBM_INVLN2N', float(128 / LN2))
h = trunc_bits(LN2 / 128, 35); const('__LIBM_LN2HIN', h); const('__LIBM_LN2LON', float(LN2 / 128 - dec_of(h)))

# log: for z in subinterval i of [0.6875, 1.375): invc (20 bits), -log(invc) = hi + lo
L = []
for i in range(128):
    base = F(0x3fe6000000000000 + (i << 45))
    import struct
    a = struct.unpack('<d', struct.pack('<Q', 0x3fe6000000000000 + (i << 45)))[0]
    b = struct.unpack('<d', struct.pack('<Q', 0x3fe6000000000000 + ((i + 1) << 45)))[0]
    if i in (79, 80): invc = 1.0
    else:
        c = (F(a) + F(b)) / 2
        invc = trunc_bits(1 / dec_of(float(c)) if False else D(1) / (dec_of(a) / 2 + dec_of(b) / 2), 20)
    lc = -(dec_of(invc).ln())
    h, l = hilo(lc)
    L += [invc, h, l]
arr('__libm_log_tab', L, 3)
h = trunc_bits(LN2, 42); const('__LIBM_LN2HI', h); const('__LIBM_LN2LO', float(LN2 - dec_of(h)))
h, l = hilo(1 / LN2); const('__LIBM_INVLN2HI', h); const('__LIBM_INVLN2LO', l)
h, l = hilo(1 / LN10); const('__LIBM_INVLN10HI', h); const('__LIBM_INVLN10LO', l)
h, l = hilo(LN2); const('__LIBM_LN2_HI', h); const('__LIBM_LN2_LO', l)

# trig: pi/2 = P1 + P2 + P3 (33 bits each) + P4
p = PI / 2; parts = []
for k in range(3):
    t = trunc_bits(p, 33); parts.append(t); p -= dec_of(t)
parts.append(float(p))
for k, v in enumerate(parts): const('__LIBM_PIO2_%d' % (k + 1), v)
h, l = hilo(PI / 2); const('__LIBM_PIO2HI', h); const('__LIBM_PIO2LO', l)
h, l = hilo(PI); const('__LIBM_PIHI', h); const('__LIBM_PILO', l)
const('__LIBM_INVPIO2', float(2 / PI))
# 2/pi in 24-bit chunks, for huge arguments
getcontext().prec = 560
from dec import pi_
P2 = 2 / pi_()
chunks = []
f = P2
for i in range(60):
    f *= 1 << 24; c = int(f); chunks.append(c); f -= c
getcontext().prec = 110
out.append('static const int __libm_2opi[60] = {')
for i in range(0, 60, 8): out.append('    ' + ', '.join('0x%06x' % c for c in chunks[i:i + 8]) + ',')
out.append('};')

# atan(i/32) = hi + lo, i = 0..32
A = []
for i in range(33):
    h, l = hilo(atan_(D(i) / 32)); A += [h, l]
arr('__libm_atan_tab', A, 2)
print('\n'.join(out))
