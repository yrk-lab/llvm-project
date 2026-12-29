/* frames: dynamic, aligned, large, and all of them across calls that keep nothing */
#include <u.h>
#include <libc.h>
static int n, bad;
static char oldp0[4];
static jmp_buf env, env2;
static void T(int ok){ n++; if(!ok){ print("frame test %d failed\n", n); bad++; } }
int clobber(int, ...);
int fill(char*, int, int);
void jump(void*, int);
#define A(m, e) ((m*)__builtin_alloca((e)*sizeof(m)))

static int dyn(int k, int a2, double d){
	char *p = A(char, k);
	int keep = a2*3;
	fill(p, k, 7);
	clobber(k, a2, d, p);
	return p[k-1] + keep + (int)d + a2;
}
static int dyn2(int k, int a2){
	int i, s = 0;
	for(i = 1; i < 5; i++){
		int *p = A(int, k*i);
		p[0] = i; p[k*i-1] = a2;
		s += clobber(1, 2, 3, 4, 5, 6, 7, 8, 9, 10) * 0 + p[0] + p[k*i-1];
	}
	return s;
}
static int al(int k, int a2){
	char *b = __builtin_alloca_with_align(70, 64*8);
	int x = k + 1;
	fill(b, 70, k);
	clobber(1);
	return (((uvlong)b & 63) == 0) * 1000 + b[69] + x + a2;
}
static int aldyn(int k, int a2){
	char *b = __builtin_alloca_with_align(70, 128*8);
	char *p = A(char, k);
	int x = k + 1;
	fill(b, 70, 3); fill(p, k, 4);
	clobber(1, 2, 3);
	return (((uvlong)b & 127) == 0) * 1000 + b[69] + p[k-1] + x + a2;
}
static int big(int k, int a2){
	char b[70000]; int i, s = 0;
	fill(b, sizeof b, k);
	for(i = 0; i < 70000; i += 10000) s += b[i];
	return s + clobber(1) * 0 + a2;
}
static int press(int k, int *v){
	/* every register live beside a large frame */
	char b[40000];
	int a=v[0],c=v[1],d=v[2],e=v[3],f=v[4],g=v[5],h=v[6],i=v[7],j=v[8],l=v[9],m=v[10],o=v[11],p=v[12],q=v[13],r=v[14],s=v[15],t=v[16],u=v[17],w=v[18],x=v[19],y=v[20],z=v[21],a1=v[22],b1=v[23],c1=v[24],d1=v[25],e1=v[26],f1=v[27];
	int lp;
	fill(b, sizeof b, 1);
	for(lp = 0; lp < k; lp++){
		b[lp*7 % 40000] = lp; b[39999] ^= lp;
		a+=b[39000]+c;c^=d;d+=e;e^=f;f+=g;g^=h;h+=i;i^=j;j+=l;l^=m;m+=o;o^=p;p+=q;q^=r;r+=s;s^=t;t+=u;u^=w;w+=x;x^=y;y+=z;z^=a1;a1+=b1;b1^=c1;c1+=d1;d1^=e1;e1+=f1;f1^=a;
	}
	return a^c^d^e^f^g^h^i^j^l^m^o^p^q^r^s^t^u^w^x^y^z^a1^b1^c1^d1^e1^f1^b[39999];
}
static int press0(int k, int *v0){
	int v[28], i, lp, t = 0, b39000 = 1;
	unsigned char last = 1;
	for(i = 0; i < 28; i++) v[i] = v0[i];
	for(lp = 0; lp < k; lp++){
		last ^= lp;
		for(i = 0; i < 28; i++){
			int nx = v[(i+1)%28];
			if(i == 0) v[0] += b39000 + nx;
			else if(i & 1) v[i] ^= nx;
			else v[i] += nx;
		}
	}
	for(i = 0; i < 28; i++) t ^= v[i];
	return t ^ (char)last;
}
static int sj(int k, int a2){
	volatile int count = 0;
	char *p = A(char, k);
	int r;
	fill(p, k, 5);
	r = setjmp(env);
	count++;
	if(r < 4) jump(env, r+1);
	return count*100 + p[k-1] + a2 + r;
}
static int sjal(int k, int a2){
	volatile char *b = __builtin_alloca_with_align(64, 64*8);
	volatile int count = 0;
	int r;
	b[5] = k;
	r = setjmp(env2);
	count++;
	if(r < 4) jump(env2, r+1);
	return count*100 + b[5] + a2 + r;
}
typedef struct Big Big;
struct Big { int a[60]; };
static int bycopy(Big b, int k){ b.a[3] += k; clobber(3); return b.a[3] + b.a[59]; }
static Big mk(int k){ Big b; int i; for(i=0;i<60;i++) b.a[i]=i*k; return b; }
static int cpy(int k){ char *p = A(char, k); Big b = mk(k); int r; p[0]=1; r = bycopy(b, k) + p[0]; return r*1000 + b.a[3]; }
static int old(c, s, f, d) char c; short s; float f; double d; { return c + s + (int)f + (int)d; }
int (*oldp)() = (int(*)())old;
static int va2(int k, ...){
	va_list a, b; int s = 0, i;
	va_start(a, k); b = a;
	for(i=0;i<k;i++) s += va_arg(a, int);
	for(i=0;i<k;i++) s += 10*va_arg(b, int);
	va_end(a); return s;
}
static double hf(double a, int b, float c, vlong d, uchar e, double f){ return a + b*2 + c*4 + d*8 + e*16 + f*32; }
extern int nowhere __attribute__((weak));
extern int nofunc(int) __attribute__((weak));
/* calls nothing but itself */
static int __attribute__((noinline)) depth(int k, volatile int *v){ int w[4]; v[0] += k; w[k&3] = k; return k == 0 ? v[0] : depth(k-1, v) + ((volatile int*)w)[k&3]; }
static int weakcall(int k){ return nofunc != 0 ? nofunc(k) : k+1; }
static char pc = -1;
static int sgn(void){ return pc < 0 && sizeof(long) == 4; }
static vlong ret64(int k){ return (vlong)k << 33; }
static __int128 wide(__int128 a, int k){ return a * k; }
static int __attribute__((noinline)) dense(int k){
	switch(k){
	case 0: return clobber(k)*0 + 5; case 1: return 77; case 2: return fill((char*)oldp0, 1, 2) + 9; case 3: return 13*k;
	case 4: return k*k; case 5: n += 0; return 3; case 6: return k ^ 0x55; case 7: return clobber(k)*0 - 5; case 8: return 1;
	case 9: return 99; case 11: return 98; case 12: return k<<3; case 14: return ~k; case 17: return 7; case 20: return 21;
	}
	return -k;
}
static int densesum(void){
	static int v[] = {5,77,10,39,16,3,6^0x55,-5,1,99,-10,98,96,-13,~14,-15,-16,7,-18,-19,21};
	int j, t = 0;
	for(j = -3; j < 40; j++) t = t*31 + (j < 0 || j > 20 ? -j : v[j]);
	return t;
}
int self(void){ return clobber(1) ; }
void main(void){
	int v[28], i;
	for(i=0;i<28;i++) v[i] = i*0x1234567 + 99;
	T(dyn(100, 5, 2.5) == 7+15+2+5);
	T(dyn(5000, 5, 2.5) == 29);
	T(dyn2(10, 3) == 10+12);
	T(al(9, 2) == 1000+9+10+2);
	T(aldyn(300, 2) == 1000+3+4+301+2);
	T(big(3, 4) == 25);
	T(press(100, v) == press0(100, v));
	T(sj(40, 3) == 500+5+3+4);
	T(sjal(9, 3) == 500+9+3+4);
	T(cpy(2) == (6+2+118+1)*1000+6);
	T(oldp(-3, 300, 2.5, 4.5) == -3+300+2+4);
	T(va2(4, 1, 2, 3, 4) == 110);
	T(va2(12, 1,1,1,1,1,1,1,1,1,1,1,1) == 132);
	T(hf(1,1,1,1,1,1) == 63);
	T(sgn());
	T(&nowhere == 0 && weakcall(4) == 5);
	{ int w = 0; T(depth(9, &w) == 90); }
	{ int j, t = 0; for(j = -3; j < 40; j++) t = t*31 + dense(j); T(t == densesum()); }
	T(ret64(5) == 5LL<<33);
	T(wide((__int128)1<<70, 3) == (__int128)3<<70);
	print("%d frame tests, %d bad\n", n, bad);
	exits(bad? "bad": nil);
}
