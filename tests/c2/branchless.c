/* `if (a > b) n++;` compiled without a branch: every kind of comparison, NaN included */
#include <stdio.h>
#include <math.h>
static int a1(int*p,int n,int t){int c=0;for(int i=0;i<n;i++)if(p[i]>t)c++;return c;}
static int a2(int*p,int n,int t){int s=0;for(int i=0;i<n;i++)if(p[i]>=t)s+=p[i];return s;}
static int a3(double*p,int n,double t){int c=0;for(int i=0;i<n;i++)if(p[i]<t)c++;return c;}
static int a4(double*p,int n,double t){int c=0;for(int i=0;i<n;i++)if(!(p[i]<t))c+=3;return c;}
static int a5(float*p,int n,float t){int c=9;for(int i=0;i<n;i++)if(p[i]!=t)c-=i;return c;}
static unsigned a6(unsigned*p,int n){unsigned h=1;for(int i=0;i<n;i++){if(p[i]&1)h^=0xEDB88320u;h=h*3;if(p[i]<h)h|=p[i];}return h;}
static long long a7(long long*p,int n,long long t){long long s=0;for(int i=0;i<n;i++){if(p[i]<=t)s-=p[i];if(p[i]==t)s++;}return s;}
static int a8(int*p,int j,int ir){if(j<ir&&p[j]<p[j+1])++j;return j;}
static int a9(double*p,int n){int c=0;for(int i=0;i<n;i++){if(p[i]>=0)c+=1;else c+=100;if(p[i]==p[i])c|=1<<20;}return c;}
static int b1(int x,int y){if(x)y+=5;if(!y)x-=2;return x*31+y;}
static int b2(int*p){int v=4;if(p)v+=1;return v;}
static int b3(unsigned char c,int n){if(c>='a'&&c<='z')n+=c;return n;}
static unsigned b4(unsigned a,unsigned b){unsigned r=a;if(a<b)r+=b;if(a>b)r-=a;if(a<=b)r^=7;return r;}
static double b5(double a,int k){int m=0;if(a>1)m=m+k;if(a<=1)m=m-k;return m;}
int main(void){ enum{N=500}; static int p[N+1];static double d[N];static float f[N];static unsigned u[N];static long long l[N]; unsigned s=12345;
 for(int i=0;i<N;i++){s=s*1103515245u+12345;p[i]=(int)(s>>8)%2000-1000;d[i]=i%17==3?NAN:i%19==4?-0.0:p[i]/7.0;f[i]=i%13==2?NAN:(float)(p[i]%5);u[i]=s;l[i]=(long long)p[i]<<((s>>20)%33);}
 for(int t=-1100;t<1200;t+=97)printf("%d %d %d %d %d %lld\n",a1(p,N,t),a2(p,N,t),a3(d,N,t/7.0),a4(d,N,t/7.0),a5(f,N,(float)(t%4)),a7(l,N,l[(t+1100)%N]));
 printf("%d %d %d %u %d\n",a3(d,N,NAN),a4(d,N,NAN),a5(f,N,NAN),a6(u,N),a9(d,N)); unsigned h=0; for(int i=0;i<N;i++)h=h*31u+(unsigned)a8(p,i,N-1); printf("%u\n",h);
 for(int x=-6;x<7;x+=2)for(int y=-5;y<1;y++)printf("%d %d %d %u ",b1(x,y),b2(x?&x:0),b3((unsigned char)(x*20+100),y),b4(x,y)); printf("\n%g %g %g\n",b5(NAN,3),b5(2,3),b5(1,3)); return 0;}
