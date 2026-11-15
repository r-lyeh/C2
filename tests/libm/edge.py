import subprocess, math, struct
inf = float('inf'); nan = float('nan')
vals = [0.0, -0.0, inf, -inf, nan, 1.0, -1.0, 0.5, -0.5, 2.0, -2.0, 1e-310, -1e-310, 5e-324, 1e-300, 1e300, -1e300, 1.7976931348623157e308,
        709.78, 709.79, -745.2, -745.1, 0.75, 6.0, 27.3, 27.2, 171.6, 171.7, -171.5, -184.5, -0.1, 3.0, 10.0, 100.0, 1e16, -1e16, 2**52 + 0.5, 0.9999999999999999, 1.0000000000000002,
        math.pi / 2, math.pi, -math.pi / 4, 1e22, 6381956970095103 * 2.0**797, 22.0, 21.9, -22.0, 40.0, -40.0, 1e-20, -1e-20]
names1 = ['exp', 'exp2', 'expm1', 'log', 'log2', 'log10', 'log1p', 'sin', 'cos', 'tan', 'atan', 'asin', 'acos', 'sinh', 'cosh', 'tanh', 'asinh', 'acosh', 'atanh', 'cbrt', 'erf', 'erfc', 'tgamma', 'lgamma']
ref = {n: getattr(math, n, None) for n in names1}
ref['exp2'] = lambda x: 2.0 ** x
ref['tgamma'] = lambda x: math.copysign(inf, x) if x == 0 else math.gamma(x)
ref['cbrt'] = getattr(math, 'cbrt', None) or (lambda x: math.copysign(abs(x) ** (1/3), x))
def safe(f, *a):
    try: return f(*a)
    except OverflowError: return inf
    except ValueError: return nan
def same(a, b):
    if math.isnan(a) and math.isnan(b): return True
    if a == b: return math.copysign(1, a) == math.copysign(1, b)
    if math.isinf(a) or math.isinf(b) or math.isnan(a) or math.isnan(b): return False
    return abs(a - b) <= 4 * math.ulp(b)
lines, exp = [], []
for n in names1:
    for v in vals:
        lines.append('%s %s' % (n, v.hex() if not math.isnan(v) else 'nan')); r = safe(ref[n], v)
        if n == 'lgamma' and v <= 0 and v == int(v) if not math.isinf(v) and not math.isnan(v) else False: r = inf
        exp.append((n, v, r))
pairs = [(x, y) for x in vals[:20] for y in [0.0, -0.0, inf, -inf, nan, 1.0, -1.0, 0.5, 2.0, 3.0, -3.0, 1e300, -1e300, 0.3]]
for n in ['pow', 'atan2', 'hypot']:
    f = {'pow': math.pow, 'atan2': math.atan2, 'hypot': math.hypot}[n]
    for x, y in pairs:
        lines.append('%s %s %s' % (n, x.hex() if not math.isnan(x) else 'nan', y.hex() if not math.isnan(y) else 'nan'))
        r = safe(f, x, y)
        if n == 'pow' and math.isnan(r) and x < 0 and y != int(y) if not (math.isnan(y) or math.isinf(y)) else False: r = nan
        if n == 'pow' and x == 0 and y < 0: r = inf if not (not math.isinf(y) and y == int(y) and int(y) % 2 and math.copysign(1, x) < 0) else -inf
        exp.append((n, (x, y), r))
out = subprocess.run([os.path.join(os.path.dirname(os.path.abspath(__file__)), 'dump')], input='\n'.join(lines).encode(), capture_output=True).stdout.decode().split()
bad = 0
for (n, v, r), o in zip(exp, out):
    g = float.fromhex(o) if 'nan' not in o else nan
    if not same(g, r):
        bad += 1
        if bad < 60: print(n, v, 'got', g, 'want', r)
print('bad', bad, 'of', len(exp))
