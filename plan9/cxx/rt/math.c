/*
 * The ISO C math.h functions that libc lacks: the float (f) and
 * long double (l) forms, long double being double, and those of
 * C99.  libc has sin cos tan asin acos atan atan2 sinh cosh tanh
 * exp log log10 pow sqrt fabs floor ceil fmod frexp ldexp modf
 * hypot.  Correct for ordinary values; errno is not set, and fma
 * is not fused.
 */
#include <u.h>
#include <libc.h>

enum
{
	ILOGB0	= -2147483647-1,	/* FP_ILOGB0, FP_ILOGBNAN */
	INTMAX	= 2147483647,
};

double	erfc(double);

#define	Two52	4503599627370496.0
#define	Ln2	0.69314718055994530942
#define	Pi	3.14159265358979323846
#define	Sqrtpi	1.77245385090551602730
#define	Sqrt2pi	2.50662827463100050242

static uvlong
bits(double x)
{
	FPdbleword w;

	w.x = x;
	return (uvlong)w.hi<<32 | w.lo;
}

static double
frombits(uvlong u)
{
	FPdbleword w;

	w.hi = u>>32;
	w.lo = u;
	return w.x;
}

static int
special(double x)
{
	return isNaN(x) || isInf(x, 0);
}

double
copysign(double x, double y)
{
	return frombits(bits(x) & ~(1ULL<<63) | bits(y) & 1ULL<<63);
}

double
trunc(double x)
{
	if(special(x))
		return x;
	return copysign(floor(fabs(x)), x);
}

double
round(double x)
{
	double t;

	if(special(x) || fabs(x) >= Two52)
		return x;
	t = floor(fabs(x));
	if(fabs(x) - t >= 0.5)
		t += 1;
	return copysign(t, x);
}

/* round to nearest, ties to even: the default rounding */
double
rint(double x)
{
	double t, d;

	if(special(x) || fabs(x) >= Two52)
		return x;
	t = floor(x);
	d = x - t;
	if(d > 0.5 || (d == 0.5 && fmod(t, 2) != 0))
		t += 1;
	return copysign(t, x);
}

double
nearbyint(double x)
{
	return rint(x);
}

long
lrint(double x)
{
	return rint(x);
}

vlong
llrint(double x)
{
	return rint(x);
}

long
lround(double x)
{
	return round(x);
}

vlong
llround(double x)
{
	return round(x);
}

double
fmin(double a, double b)
{
	if(isNaN(a))
		return b;
	if(isNaN(b))
		return a;
	return a < b ? a : b;
}

double
fmax(double a, double b)
{
	if(isNaN(a))
		return b;
	if(isNaN(b))
		return a;
	return a > b ? a : b;
}

double
fdim(double a, double b)
{
	if(isNaN(a) || isNaN(b))
		return NaN();
	return a > b ? a - b : 0;
}

double
nextafter(double x, double y)
{
	uvlong u;

	if(isNaN(x) || isNaN(y))
		return NaN();
	if(x == y)
		return y;
	if(x == 0)
		return copysign(frombits(1), y);
	u = bits(x);
	if((x < y) == (x > 0))
		u++;
	else
		u--;
	return frombits(u);
}

double
nexttoward(double x, double y)
{
	return nextafter(x, y);
}

double
remquo(double x, double y, int *quo)
{
	double ax, ay, ar, r8;
	int n;

	*quo = 0;
	if(isNaN(x) || isNaN(y) || isInf(x, 0) || y == 0)
		return NaN();
	ax = fabs(x);
	ay = fabs(y);
	ar = fmod(ax, ay);
	/* the low bits of the quotient */
	r8 = fmod(ax, 8*ay);
	n = floor((r8 - ar)/ay + 0.5);
	if(ar > ay/2 || (ar == ay/2 && (n & 1))){
		ar -= ay;
		n++;
	}
	n &= 7;
	*quo = (x < 0) != (y < 0) ? -n : n;
	return x < 0 ? -ar : ar;
}

double
remainder(double x, double y)
{
	int q;

	return remquo(x, y, &q);
}

double
cbrt(double x)
{
	double a, y;

	if(x == 0 || special(x))
		return x;
	a = fabs(x);
	y = pow(a, 1.0/3);
	y -= (y*y*y - a)/(3*y*y);
	return copysign(y, x);
}

double
exp2(double x)
{
	if(x == floor(x) && fabs(x) < 2000)
		return ldexp(1, x);
	return pow(2, x);
}

double
expm1(double x)
{
	double u;

	if(special(x))
		return x > 0 || isNaN(x) ? exp(x) : -1;
	u = exp(x);
	if(u == 1)
		return x;
	if(u-1 == -1)
		return -1;
	return (u-1)*x/log(u);
}

double
log1p(double x)
{
	double u;

	if(special(x))
		return log(1+x);
	u = 1+x;
	if(u == 1)
		return x;
	return log(u)*x/(u-1);
}

double
log2(double x)
{
	double m;
	int e;

	if(x <= 0 || special(x))
		return log(x)/Ln2;
	m = frexp(x, &e);
	if(m == 0.5)
		return e-1;
	return e + log(m)/Ln2;
}

int
ilogb(double x)
{
	int e;

	if(x == 0 || isNaN(x))
		return ILOGB0;
	if(isInf(x, 0))
		return INTMAX;
	frexp(x, &e);
	return e-1;
}

double
logb(double x)
{
	if(x == 0)
		return Inf(-1);
	if(isNaN(x))
		return x;
	if(isInf(x, 0))
		return Inf(1);
	return ilogb(x);
}

double
scalbn(double x, int n)
{
	return ldexp(x, n);
}

double
scalbln(double x, long n)
{
	return ldexp(x, n);
}

double
nan(char*)
{
	return NaN();
}

double
asinh(double x)
{
	double a;

	if(special(x))
		return x;
	a = fabs(x);
	return copysign(log1p(a + a*a/(1 + sqrt(1 + a*a))), x);
}

double
acosh(double x)
{
	if(x < 1)
		return NaN();
	if(x > 1e8)
		return log(x) + Ln2;
	return log(x + sqrt(x*x - 1));
}

double
atanh(double x)
{
	if(fabs(x) > 1)
		return NaN();
	return 0.5*log1p(2*x/(1-x));
}

double
fma(double x, double y, double z)
{
	return x*y + z;
}

/*
 * erf by its series of positive terms below 3, erfc by its
 * continued fraction above 2.
 */
double
erf(double x)
{
	double a, sum, term;
	int n;

	if(isNaN(x))
		return x;
	a = fabs(x);
	if(a >= 6)
		return copysign(1, x);
	if(a >= 3)
		return copysign(1 - erfc(a), x);
	sum = term = a;
	for(n = 0; n < 200 && term > sum*1e-17; n++){
		term *= 2*a*a/(2*n+3);
		sum += term;
	}
	return copysign(2/Sqrtpi*exp(-a*a)*sum, x);
}

double
erfc(double x)
{
	double k;
	int n;

	if(isNaN(x))
		return x;
	if(x < 0)
		return 2 - erfc(-x);
	if(x < 2)
		return 1 - erf(x);
	if(x > 27)
		return 0;
	k = x;
	for(n = 200; n >= 1; n--)
		k = x + (n/2.0)/k;
	return exp(-x*x)/Sqrtpi/k;
}

/* Lanczos, g = 7 */
static double lanczos[] = {
	0.99999999999980993,
	676.5203681218851,
	-1259.1392167224028,
	771.32342877765313,
	-176.61502916214059,
	12.507343278686905,
	-0.13857109526572012,
	9.9843695780195716e-6,
	1.5056327351493116e-7,
};

static double
lanczossum(double x)
{
	double a;
	int i;

	a = lanczos[0];
	for(i = 1; i < nelem(lanczos); i++)
		a += lanczos[i]/(x+i);
	return a;
}

double
lgamma(double x)
{
	double t;

	if(isNaN(x))
		return x;
	if(isInf(x, 0))
		return Inf(1);
	if(x <= 0 && x == floor(x))
		return Inf(1);
	if(x == 1 || x == 2)
		return 0;
	if(x < 0.5)
		return log(Pi/fabs(sin(Pi*x))) - lgamma(1-x);
	x -= 1;
	t = x + 7.5;
	return log(Sqrt2pi) + (x+0.5)*log(t) - t + log(lanczossum(x));
}

double
tgamma(double x)
{
	double t, h, r;
	int i;

	if(isNaN(x))
		return x;
	if(x == 0)
		return copysign(Inf(1), x);
	if(isInf(x, 0))
		return x > 0 ? x : NaN();
	if(x < 0 && x == floor(x))
		return NaN();
	if(x > 171.7)
		return Inf(1);
	if(x == floor(x)){
		r = 1;
		for(i = 2; i < x; i++)
			r *= i;
		return r;
	}
	if(x < 0.5)
		return Pi/(sin(Pi*x)*tgamma(1-x));
	x -= 1;
	t = x + 7.5;
	h = pow(t, (x+0.5)/2);
	return Sqrt2pi*h*(h*exp(-t))*lanczossum(x);
}

/* float: computed in double */
static float
fnext(float x, double y)
{
	union {
		float	f;
		u32int	u;
	} v;

	if(isNaN(x) || isNaN(y))
		return NaN();
	if(x == y)
		return y;
	if(x == 0){
		v.u = 1;
		return y > 0 ? v.f : -v.f;
	}
	v.f = x;
	if((x < y) == (x > 0))
		v.u++;
	else
		v.u--;
	return v.f;
}

float acosf(float x) { return acos(x); }
float asinf(float x) { return asin(x); }
float atanf(float x) { return atan(x); }
float atan2f(float y, float x) { return atan2(y, x); }
float cosf(float x) { return cos(x); }
float sinf(float x) { return sin(x); }
float tanf(float x) { return tan(x); }
float acoshf(float x) { return acosh(x); }
float asinhf(float x) { return asinh(x); }
float atanhf(float x) { return atanh(x); }
float coshf(float x) { return cosh(x); }
float sinhf(float x) { return sinh(x); }
float tanhf(float x) { return tanh(x); }
float expf(float x) { return exp(x); }
float exp2f(float x) { return exp2(x); }
float expm1f(float x) { return expm1(x); }
float logf(float x) { return log(x); }
float log10f(float x) { return log10(x); }
float log1pf(float x) { return log1p(x); }
float log2f(float x) { return log2(x); }
float logbf(float x) { return logb(x); }
float cbrtf(float x) { return cbrt(x); }
float fabsf(float x) { return fabs(x); }
float sqrtf(float x) { return sqrt(x); }
float erff(float x) { return erf(x); }
float erfcf(float x) { return erfc(x); }
float lgammaf(float x) { return lgamma(x); }
float tgammaf(float x) { return tgamma(x); }
float ceilf(float x) { return ceil(x); }
float floorf(float x) { return floor(x); }
float nearbyintf(float x) { return rint(x); }
float rintf(float x) { return rint(x); }
float roundf(float x) { return round(x); }
float truncf(float x) { return trunc(x); }
float fmodf(float x, float y) { return fmod(x, y); }
float powf(float x, float y) { return pow(x, y); }
float hypotf(float x, float y) { return hypot(x, y); }
float remainderf(float x, float y) { return remainder(x, y); }
float copysignf(float x, float y) { return copysign(x, y); }
float nextafterf(float x, float y) { return fnext(x, y); }
float nexttowardf(float x, double y) { return fnext(x, y); }
float fdimf(float x, float y) { return fdim(x, y); }
float fmaxf(float x, float y) { return fmax(x, y); }
float fminf(float x, float y) { return fmin(x, y); }
float frexpf(float x, int *e) { return frexp(x, e); }
float ldexpf(float x, int n) { return ldexp(x, n); }
float scalbnf(float x, int n) { return ldexp(x, n); }
float scalblnf(float x, long n) { return ldexp(x, n); }
int ilogbf(float x) { return ilogb(x); }
long lrintf(float x) { return rint(x); }
vlong llrintf(float x) { return rint(x); }
long lroundf(float x) { return round(x); }
vlong llroundf(float x) { return round(x); }
float remquof(float x, float y, int *q) { return remquo(x, y, q); }
float nanf(char*) { return NaN(); }
float fmaf(float x, float y, float z) { return (double)x*y + z; }

float
modff(float x, float *ip)
{
	double i, f;

	f = modf(x, &i);
	*ip = i;
	return f;
}

/* long double is double */
double acosl(double x) { return acos(x); }
double asinl(double x) { return asin(x); }
double atanl(double x) { return atan(x); }
double atan2l(double y, double x) { return atan2(y, x); }
double cosl(double x) { return cos(x); }
double sinl(double x) { return sin(x); }
double tanl(double x) { return tan(x); }
double acoshl(double x) { return acosh(x); }
double asinhl(double x) { return asinh(x); }
double atanhl(double x) { return atanh(x); }
double coshl(double x) { return cosh(x); }
double sinhl(double x) { return sinh(x); }
double tanhl(double x) { return tanh(x); }
double expl(double x) { return exp(x); }
double exp2l(double x) { return exp2(x); }
double expm1l(double x) { return expm1(x); }
double logl(double x) { return log(x); }
double log10l(double x) { return log10(x); }
double log1pl(double x) { return log1p(x); }
double log2l(double x) { return log2(x); }
double logbl(double x) { return logb(x); }
double cbrtl(double x) { return cbrt(x); }
double fabsl(double x) { return fabs(x); }
double sqrtl(double x) { return sqrt(x); }
double erfl(double x) { return erf(x); }
double erfcl(double x) { return erfc(x); }
double lgammal(double x) { return lgamma(x); }
double tgammal(double x) { return tgamma(x); }
double ceill(double x) { return ceil(x); }
double floorl(double x) { return floor(x); }
double nearbyintl(double x) { return rint(x); }
double rintl(double x) { return rint(x); }
double roundl(double x) { return round(x); }
double truncl(double x) { return trunc(x); }
double fmodl(double x, double y) { return fmod(x, y); }
double powl(double x, double y) { return pow(x, y); }
double hypotl(double x, double y) { return hypot(x, y); }
double remainderl(double x, double y) { return remainder(x, y); }
double copysignl(double x, double y) { return copysign(x, y); }
double nextafterl(double x, double y) { return nextafter(x, y); }
double nexttowardl(double x, double y) { return nextafter(x, y); }
double fdiml(double x, double y) { return fdim(x, y); }
double fmaxl(double x, double y) { return fmax(x, y); }
double fminl(double x, double y) { return fmin(x, y); }
double frexpl(double x, int *e) { return frexp(x, e); }
double ldexpl(double x, int n) { return ldexp(x, n); }
double modfl(double x, double *ip) { return modf(x, ip); }
double scalbnl(double x, int n) { return ldexp(x, n); }
double scalblnl(double x, long n) { return ldexp(x, n); }
int ilogbl(double x) { return ilogb(x); }
long lrintl(double x) { return rint(x); }
vlong llrintl(double x) { return rint(x); }
long lroundl(double x) { return round(x); }
vlong llroundl(double x) { return round(x); }
double remquol(double x, double y, int *q) { return remquo(x, y, q); }
double nanl(char*) { return NaN(); }
double fmal(double x, double y, double z) { return x*y + z; }
