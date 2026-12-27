#!/usr/bin/env python3
"""Random loops over memory that overlaps (ir_apart, ir_carry) and random selections (ir_select), against gcc.
   python3 tests/fuzz_loops.py [first seed] [how many]      needs gcc (or CC=...); a program that differs is kept in /tmp"""
import os, random, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C2 = os.environ.get('C2', os.path.join(ROOT, 'c2'))
CC = os.environ.get('CC', 'gcc')

def overlaps(seed):
    """loops that store where they (perhaps) read: tables of valid pointers overwriting themselves, arrays at any distance"""
    R=random.Random(seed); o=['#include <stdio.h>','#include <string.h>','typedef unsigned char u8; typedef unsigned short u16; typedef unsigned u32;','static long U[96]; static union { long l[80]; char c[640]; } B;']
    calls=[]; nf=6
    for f in range(nf):
        kind=R.choice('ppiii')
        if kind=='p':   # tables of pointers, all valid, that a loop may overwrite
            n=R.choice(['int n','long n']); it=R.choice(['int','long','int'])
            body=[]
            lv=lambda: R.choice(['a[i][%s]','b[i][%s]','c[%s]','b[k][%s]','a[k][%s]','a[%s][i]','(*c0)[%s]'])%R.choice(['j','j','j+1','j','k','i','0'])
            for _ in range(R.randint(1,3)):
                t=lv().replace('a[j][i]','a[i][j]')
                e=R.choice([lv(),'(%s ? %s : %s)'%(R.choice(['j & 1','%s > %s'%(lv(),lv()),'j > k']),lv(),lv()),lv()])
                s='%s = %s;'%(t,e)
                if R.random()<.25: s='if (%s) %s'%(R.choice(['j & 1','j != k','%s < %s'%(lv(),lv())]),s)
                if R.random()<.1: s='if (j == %d) break; '%R.randint(2,14)+s
                body.append(s)
            inner=''
            if R.random()<.35: inner='for (%s q = 0; q < n; q++) { %s }'%(it,R.choice(['s += (%s) > (%s);'%(lv().replace('j','q'),lv()),'if ((%s) == (%s)) s++;'%(lv().replace('j','q'),lv())]))
            pos=R.random()<.5
            st=R.choice([0,0,1]); cmp=R.choice(['<','<','<','<='])
            o.append('static long f%d(long **a, long **b, long **c, long ***c0, int i, int k, %s) { long s = 0; for (%s j = %d; j %s n; j++) { %s %s %s } return s; }'%(f,n,it,st,cmp,inner if pos else '',' '.join(body),'' if pos else inner))
            for _ in range(5):
                g=lambda: '(long **)&U[%d]'%R.randint(0,40)
                calls.append('init(%d); c0 = (long **)&U[%d]; r = f%d(%s, %s, %s, &c0, %d, %d, %d); show(r);'%(R.randint(0,9999),R.randint(0,40),f,g(),g(),g(),R.randint(0,7),R.randint(0,7),R.choice([0,1,3,6,9,12,15])))
        else:
            ty=[R.choice(['int','int','long','u8','signed char','short','u16','u32','double','float']) for _ in range(3)]
            if R.random()<.6: ty[1]=ty[0]
            it=R.choice(['int','long','int','u32']); up=R.random()<.75 or it=='u32'
            stp=R.choice([1,1,1,1,2,3]); body=[]
            ix=lambda: R.choice(['i','i','i-1','i+1','i-2','i','i+%d'%stp,'i-%d'%stp])
            rd=lambda: R.choice(['a[%s]','a[%s]','b[%s]','c[%s]'])%ix() if R.random()<.85 else R.choice(['*b','*c','c[1]','(long)i','7','n','a[3]'])
            for _ in range(R.randint(1,2)):
                e=rd()
                for _ in range(R.randint(0,3)): e='%s %s %s'%(e,R.choice('++-*' if 'double' in ty or 'float' in ty else '++-*^&'),rd())
                t=R.choice(['a[%s]'%ix(),'a[%s]'%ix(),'a[%s]'%ix(),'b[%s]'%ix(),'*c','s'])
                s='%s %s %s;'%(t,R.choice(['=','=','+=']),e)
                q=R.random()
                if q<.15: s='if (%s > %s) %s'%(rd(),rd(),s)
                elif q<.25: s='{ %s x = %s; if (x < %s) x = %s; a[i] = x; }'%(ty[0],e,rd(),rd())
                elif q<.3: s='if (%s == 9) break; '%rd()+s
                body.append(s)
            if up: h='for (%s i = 3; i < n; i += %d)'%(it,stp)
            else: h='for (%s i = n - 1; i >= 3; i -= %d)'%(it,stp)
            o.append('static long f%d(%s *a, %s *b, %s *c, int n) { double s = 0; %s { %s } return s > -1e15 && s < 1e15 ? (long)s : 1; }'%(f,ty[0],ty[1],ty[2],h,' '.join(body)))
            for _ in range(5):
                g=lambda t: '(%s *)&B.c[%d]'%(t,8*R.randint(0,16)+(R.randint(0,7) if R.random()<.3 else 0))
                calls.append('fill(%d, %d); r = f%d(%s, %s, %s, %d); sum(r);'%(R.randint(0,999),'double' in ty or 'float' in ty,f,g(ty[0]),g(ty[1]),g(ty[2]),R.choice([3,4,5,8,9,13,20,40])))
    o.append('''static void init(unsigned s) { for (int i = 0; i < 96; i++) s = s * 1103515245u + 12345u, U[i] = (long)&U[s / 65536 % 48]; }
static void show(long r) { unsigned long h = r; for (int i = 0; i < 96; i++) h = h * 31 + (unsigned long)(((long *)U[i]) - U); printf("%lx\\n", h); }
static void fill(unsigned s, int fp) { for (int i = 0; i < 640; i++) s = s * 1103515245u + 12345u, B.c[i] = fp ? 0 : s / 65536 % 11; if (fp) for (int i = 0; i < 80; i++) B.l[i] = 0; }
static void sum(long r) { unsigned long h = r; for (int i = 0; i < 80; i++) h = h * 31 + B.l[i]; printf("%lx\\n", h); }''')
    main='int main(void) { long r; long **c0; '+'\n  '.join(calls)+' (void)c0; return 0; }'
    # prototypes first
    return '\n'.join(o)+'\n'+main+'\n'

def selections(seed):
    """?: and small ifs on every integer type"""
    R=random.Random(seed); o=['#include <stdio.h>','#include <stdlib.h>']; calls=[]
    T=['int','long','unsigned','unsigned long','short','unsigned char','signed char']
    for f in range(6):
        ty=[R.choice(T[:4] if R.random()<.7 else T) for _ in range(5)]; v=['x','y','z','p','q']
        def at(): return R.choice(v+v+['a[i]','b[i]',str(R.choice([0,1,-1,2,5,100,-7,2147483647]))])
        def ar(d=0): return at() if d>1 or R.random()<.5 else '(%s %s %s)'%(ar(d+1),R.choice(['+','-','&','|','^','+']),ar(d+1))
        def cond():
            c='%s %s %s'%(ar(1),R.choice(['<','<=','>','>=','==','!=']),ar(1)) if R.random()<.8 else R.choice(['%s & 1','%s','!%s','%s & 6'])%at()
            if R.random()<.12: c='%s %s %s'%(c,R.choice(['&&','||']),'%s < %s'%(at(),at()))
            if R.random()<.1: c='(double)%s %s %s * 0.5'%(at(),R.choice(['<','>=','==']),at())
            return c
        b=[]
        for _ in range(R.randint(2,5)):
            k=R.random(); t=R.choice(v)
            if k<.4: b.append('%s = %s ? %s : %s;'%(t,cond(),ar(),ar()))
            elif k<.65: b.append('if (%s) %s = %s;'%(cond(),t,ar()))
            elif k<.8:
                t2=R.choice(v); b.append('if (%s) { %s = %s; %s = %s; }'%(cond(),t,ar(),t2,ar())+(' else %s = %s;'%(R.choice([t,t2]),ar()) if R.random()<.5 else ''))
            elif k<.9: b.append('%s %s %s;'%(t,R.choice(['=','+=','^=']),ar()))
            else: b.append('s += %s;'%ar())
        o.append('__attribute__((noinline)) static unsigned long f%d(int *a, long *b, int n, %s) { unsigned long s = 0; for (int i = 0; i < n; i++) { %s s = s * 31 + (unsigned long)%s; } return s ^ (unsigned long)x * 3 ^ (unsigned long)y * 5 ^ (unsigned long)z * 7 ^ (unsigned long)p * 11 ^ (unsigned long)q; }'%(f,', '.join('%s %s'%z for z in zip(ty,v)),' '.join(b),R.choice(v)))
        for _ in range(4): calls.append('printf("%%lx\\n", f%d(A, B, %d, %s));'%(f,R.choice([0,1,2,5,30]),', '.join(str(R.choice([0,1,-1,3,5,7,100,-100,2147483647,R.randint(-9,9),4294967296])) for _ in range(5))))
    o.append('int main() { static int A[40]; static long B[40]; srand(%d); for (int i = 0; i < 40; i++) A[i] = rand() %% 21 - 10, B[i] = rand() %% 5 ? rand() %% 21 - 10 : (long)rand() << 20; %s return 0; }'%(seed,' '.join(calls)))
    return '\n'.join(o)+'\n'

def crowded(seed):
    """?: with more values alive than there are registers"""
    R=random.Random(seed); o=['#include <stdio.h>']; calls=[]
    for f in range(4):
        n=R.randint(12,34); ty=[R.choice(['int','int','long','unsigned','unsigned long','int']) for _ in range(n)]
        v=['v%d'%i for i in range(n)]; p=lambda: R.choice(v)
        cmp=lambda: '%s %s %s'%(p(),R.choice(['<','<=','>','>=','==','!=','<']),R.choice([p(),p(),p(),str(R.choice([0,3,-1,100000,5000000000]))]))
        b=[]
        for _ in range(R.randint(4,14)):
            k=R.random(); t=p()
            if k<.6: b.append('%s = %s ? %s : %s;'%(t,cmp(),p(),R.choice([p(),t,p()+' + 1',str(R.randint(-9,9))])))
            elif k<.75: b.append('if (%s) %s = %s;'%(cmp(),t,p()))
            elif k<.85: b.append('if (%s) { %s = %s; %s = %s; }'%(cmp(),t,p(),p(),p()))
            else: b.append('%s = q[(unsigned)%s %% 8 + (unsigned)%s %% 4] < %s ? q[(unsigned)%s %% 8] : %s;'%(t,p(),p(),p(),p(),p()))
        mix=' '.join('%s %s %s;'%(v[i],R.choice(['+=','^=','-=']),v[(i*7+1)%n]) for i in range(n))
        o.append('__attribute__((noinline)) static unsigned long f%d(long *q, int n) { %s for (int w = 0; w < n; w++) { %s %s %s } return %s; }'%(f,' '.join('%s v%d = q[%d];'%(ty[i],i,i%12) for i in range(n)),' '.join(b),mix,R.choice(['','printf("%d", (int)'+v[0]+' & 1);' if R.random()<.3 else '']),' + '.join('(unsigned long)%s * %d'%(x,i*2+1) for i,x in enumerate(v))))
        for k in (0,1,9): calls.append('for (int i = 0; i < 12; i++) q[i] = i * %d %% 13 - 5; printf("%%lx\\n", f%d(q, %d));'%(R.randint(1,99),f,k))
    o.append('int main(void) { long q[12]; %s return 0; }'%' '.join(calls)); return '\n'.join(o)+'\n'

def output(cmd):
    try: p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=30)
    except subprocess.TimeoutExpired: return 'timeout'
    return p.stdout if p.returncode == 0 else 'exit code %d' % p.returncode

def main():
    first, count = [int(a) for a in (sys.argv[1:3] + ['1', '200'][len(sys.argv) - 1:])]
    same = differ = 0
    with tempfile.TemporaryDirectory() as d:
        src, exe = os.path.join(d, 'a.c'), os.path.join(d, 'a')
        for seed in range(first, first + count):
            for make in (overlaps, selections, crowded):
                text = make(seed)
                open(src, 'w').write(text)
                if subprocess.run([CC, '-w', '-O1', '-fwrapv', '-fno-strict-aliasing', '-ffp-contract=off', '-o', exe, src]).returncode: continue
                want, o0, o2 = output([exe]), output([C2, '-O0', src]), output([C2, '-O2', src])
                if o2 == want or o2 == o0: same += 1; continue   # (-O0 differs from gcc too: undefined, a double out of a short's range)
                differ += 1
                keep = os.path.join(tempfile.gettempdir(), 'c2_%s_%d.c' % (make.__name__, seed))
                open(keep, 'w').write(text)
                print('differs:', keep, flush=True)
    print('%d same, %d differ' % (same, differ))
    return 1 if differ else 0

if __name__ == '__main__': sys.exit(main())
