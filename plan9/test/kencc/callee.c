#include <u.h>
#include <libc.h>
#include "abi.h"

int	shared = 42;
static int	twice(int x) { return 2*x; }
static int	neg(int x) { return -x; }
char	*table[] = { "zero", "one", "two" };
int	(*fns[])(int) = { twice, neg };

int
ichar(char c, short s, int i, vlong v)
{
	return c + s*10 + i*100 + (int)(v*1000);
}

int
iuchar(uchar c, ushort s, uint i, uvlong v)
{
	return c == 0xfe && s == 0xfffd && i == 0xfffffffc
		&& v == 0xfffffffffffffffbULL;
}

schar	retschar(int x) { return x; }
uchar	retuchar(int x) { return x; }
short	retshort(int x) { return x; }
ushort	retushort(int x) { return x; }

vlong	vfirst(vlong v, int i) { return v - i; }
char*	pfirst(char *p, int i) { return p + i; }
double	dfirst(double d, int i, float f) { return d*i + f; }
float	ffirst(float a, float b) { return a - b; }

double
many(int a, double b, char c, float d, vlong e, short f, double g, char *h)
{
	return a + b*2 + c*3 + d*4 + e*5 + f*6 + g*7 + h[0]*8;
}

int	s1(S1 s, int i) { return s.c*10 + i; }
int	s3(S3 s, int i) { return s.c[0]*1000 + s.c[1]*100 + s.c[2]*10 + i; }
int	s8(S8 a, S8 b) { return a.a*1000 + a.b*100 + b.a*10 + b.b; }
double	s16(int i, S16 s, int j) { return i*100 + s.a*10 + s.d + j*1000; }

int
s28(S28 s, int i)
{
	int j, n;

	n = i;
	for(j = 0; j < 7; j++)
		n = n*3 + s.a[j];
	return n;
}

double
mix(Mix m, Mix *p)
{
	m.c++;		/* the callee's own copy */
	return (int)m.c + m.s + m.f + m.d + m.p[0] + m.l
		- ((int)p->c + p->s + p->f + p->d + p->p[0] + p->l);
}

int	sub(Sub s) { return s.before*1000 + s.a*100 + s.b*10 + s.after; }
double	un(U a, U b) { return a.d - b.d; }

S1	rets1(int c) { S1 s; s.c = c; return s; }
S8	rets8(int a, int b) { S8 s; s.a = a; s.b = b; return s; }
S16	rets16(vlong a, double d) { S16 s; s.a = a; s.d = d; return s; }

S28
rets28(S28 s, int i)
{
	int j;

	for(j = 0; j < 7; j++)
		s.a[j] *= i;
	return s;
}

Mix
retmix(int i, double d)
{
	Mix m;

	m.c = i;
	m.s = -i;
	m.f = d;
	m.d = d*2;
	m.p = table[1];
	m.l = -100000;
	return m;
}

int
sum(int n, ...)
{
	va_list a;
	int t;

	t = 0;
	va_start(a, n);
	while(n-- > 0)
		t = t*10 + va_arg(a, int);
	va_end(a);
	return t;
}

double
dsum(char *fmt, ...)
{
	va_list a;
	double t;
	S16 s;

	t = 0;
	va_start(a, fmt);
	for(; *fmt; fmt++)
		switch(*fmt){
		case 'd':
			t += va_arg(a, int);
			break;
		case 'v':
			t += va_arg(a, vlong);
			break;
		case 'f':
			t += va_arg(a, double);
			break;
		case 's':
			t += va_arg(a, char*)[0];
			break;
		case 'S':
			s = va_arg(a, S16);
			t += s.a + s.d;
			break;
		}
	va_end(a);
	return t;
}

int
callback(int (*f)(int, double), int n)
{
	int i, t;

	t = 0;
	for(i = 0; i < n; i++)
		t += (*f)(i, i*0.5);
	tentative = t;
	return t;
}
