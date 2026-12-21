/* fill and copy loops, which become memset and memmove from 64 bytes on: short, empty, overlapping both
   ways, bytes that repeat and that do not, -0.0, volatile */
#include <stdio.h>
#include <string.h>
#include <math.h>
#define N 1000
static int gi[N+8]; static char gc[N+8]; static double gd[N+8]; static float gf[N+8]; static short gs[N+8]; static long long gl[N+8];
static int src[N+8];
static void z1(int n){ for(int i=0;i<n;i++) gi[i]=0; }
static void z2(char*p,int n,int c){ for(int i=0;i<n;i++) p[i]=c; }
static void z3(double*p,size_t n){ for(size_t i=0;i<n;i++) p[i]=0; }
static void z4(float*p,unsigned a,unsigned b){ for(unsigned i=a;i<=b;i++) p[i]=0.0f; }
static void z5(short*p,int n){ for(int i=3;i<=n;i++) p[i]=-1; }
static int z6(long long*p,int n){ int i; for(i=0;i<n;i++) p[i]=0; return i; }
static void z7(double*p,int n){ for(int i=0;i<n;i++) p[i]=-0.0; }
static void z8(int*p,int n){ for(int i=0;i<n;i++) p[i]=0x01010101; }
static void z9(int*p,int n){ for(int i=0;i<n;i++) p[i]=1; }
static void c1(int*d,int*s,int n){ for(int i=0;i<n;i++) d[i]=s[i]; }
static void c2(char*d,const char*s,int n){ for(int i=0;i<n;i++) d[i]=s[i]; }
static void c3(int*d,int n){ for(int i=0;i<n;i++) d[i+1]=d[i]; }
static void c4(int*d,int n){ for(int i=0;i<n;i++) d[i]=d[i+3]; }
static void c5(double*d,double*s,long n){ for(long i=0;i<n;i++) d[i]=s[i]; }
static void c6(int*d,unsigned char*s,int n){ for(int i=0;i<n;i++) d[i]=s[i]; }
static void v1(volatile char*p,int n){ for(int i=0;i<n;i++) p[i]=7; }
static unsigned hash(const void*p,int n){ const unsigned char*c=p; unsigned h=17; while(n--) h=h*31+*c++; return h; }
static void fill(void){ for(int i=0;i<N+8;i++){ gi[i]=i*7+1; gc[i]=(char)(i*3+1); gd[i]=i+.5; gf[i]=i+.25f; gs[i]=(short)(i*5); gl[i]=i*99ll+1; src[i]=i*i+3; } }
static void show(const char*w,int n){ printf("%s %d: %x %x %x %x %x %x\n",w,n,hash(gi,sizeof gi),hash(gc,sizeof gc),hash(gd,sizeof gd),hash(gf,sizeof gf),hash(gs,sizeof gs),hash(gl,sizeof gl)); fill(); }
int main(void){ static const int ns[]={-5,0,1,7,8,16,17,63,64,65,1000}; fill();
 for(int k=0;k<(int)(sizeof ns/sizeof*ns);k++){ int n=ns[k];
  z1(n);show("z1",n); z2(gc,n,300+k);show("z2",n); if(n>=0){z3(gd,(size_t)n);show("z3",n); z4(gf,1,(unsigned)n);show("z4",n);} z5(gs,n);show("z5",n);
  printf("%d\n",z6(gl,n));show("z6",n); z7(gd,n);show("z7",n); z8(gi,n);show("z8",n); z9(gi,n);show("z9",n);
  c1(gi,src,n);show("c1",n); c2(gc,gc+1,n);show("c2",n); c2(gc+1,gc,n);show("c2b",n); c3(gi,n);show("c3",n); c4(gi,n);show("c4",n); c5(gd,gd,n);show("c5",n); c6(gi,(unsigned char*)gc,n);show("c6",n);
  c1(gi+2,gi,n);show("c1o",n); c1(gi,gi+2,n);show("c1u",n); v1(gc,n);show("v1",n); }
 return 0; }
