/*
 * The C99 functions that neither APE nor LLVM's libc (as
 * generic code) provides: the double inverse hyperbolics,
 * lgamma and tgamma, and the float twins of erfc, lgamma and
 * tgamma.  Plain formulas, not the last word in accuracy.
 */
#include <math.h>
#include <errno.h>

#define LN2	0.69314718055994530942

extern int signgam;	/* math/gamma.c */

double
acosh(double x)
{
	if(x < 1){
		errno = EDOM;
		return NAN;
	}
	if(x > 1e8)
		return log(x) + LN2;
	return log(x + sqrt(x*x - 1));
}

double
asinh(double x)
{
	double a;

	a = fabs(x);
	if(a > 1e8)
		a = log(a) + LN2;
	else if(a < 1e-8)
		return x;
	else
		a = log1p(a + a*a/(1 + sqrt(1 + a*a)));
	return copysign(a, x);
}

double
atanh(double x)
{
	double a;

	a = fabs(x);
	if(a > 1){
		errno = EDOM;
		return NAN;
	}
	if(a == 1){
		errno = ERANGE;
		return copysign(HUGE_VAL, x);
	}
	return copysign(0.5 * log1p(2*a/(1 - a)), x);
}

/* APE's gamma is log|Γ(x)| and sets signgam */
double
lgamma(double x)
{
	extern double gamma(double);

	if(isinf(x))
		return HUGE_VAL;
	if(x <= 0 && x == floor(x)){
		errno = ERANGE;
		return HUGE_VAL;
	}
	return gamma(x);
}

double
tgamma(double x)
{
	double l;

	if(isnan(x))
		return x;
	if(x == 0){
		errno = ERANGE;
		return copysign(HUGE_VAL, x);
	}
	if(x < 0 && x == floor(x)){
		errno = EDOM;
		return NAN;
	}
	l = lgamma(x);
	if(l > 709.78){
		errno = ERANGE;
		return signgam < 0 ? -HUGE_VAL : HUGE_VAL;
	}
	return signgam < 0 ? -exp(l) : exp(l);
}

float
erfcf(float x)
{
	return erfc(x);
}

float
lgammaf(float x)
{
	return lgamma(x);
}

float
tgammaf(float x)
{
	return tgamma(x);
}
