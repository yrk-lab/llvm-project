/* C99 fenv.h over the SSE control and status register */
#include <fenv.h>

enum {
	Masks	= 0x1f80,	/* trap enables, inverted: 1 masks */
	MaskShift	= 7,
	Round	= 0x6000,
};

/* IEEE defaults, which _callmain sets: no traps, round to nearest */
const fenv_t __fe_dfl_env = { Masks };

static unsigned int
getcsr(void)
{
	unsigned int csr;

	__asm__ volatile("stmxcsr %0" : "=m"(csr));
	return csr;
}

static void
setcsr(unsigned int csr)
{
	__asm__ volatile("ldmxcsr %0" : : "m"(csr));
}

int
feclearexcept(int e)
{
	setcsr(getcsr() & ~(e & FE_ALL_EXCEPT));
	return 0;
}

int
fegetexceptflag(fexcept_t *f, int e)
{
	*f = getcsr() & e & FE_ALL_EXCEPT;
	return 0;
}

int
feraiseexcept(int e)
{
	volatile double a, b;

	/* raise them for real, so that enabled traps fire */
	if(e & FE_INVALID){
		a = 0.0;
		b = a / a;
	}
	if(e & FE_DIVBYZERO){
		a = 1.0;
		b = 0.0;
		a = a / b;
	}
	setcsr(getcsr() | (e & FE_ALL_EXCEPT));
	return 0;
}

int
fesetexceptflag(const fexcept_t *f, int e)
{
	e &= FE_ALL_EXCEPT;
	setcsr((getcsr() & ~e) | (*f & e));
	return 0;
}

int
fetestexcept(int e)
{
	return getcsr() & e & FE_ALL_EXCEPT;
}

int
fegetround(void)
{
	return getcsr() & Round;
}

int
fesetround(int r)
{
	if(r & ~Round)
		return -1;
	setcsr((getcsr() & ~Round) | r);
	return 0;
}

int
fegetenv(fenv_t *env)
{
	env->__mxcsr = getcsr();
	return 0;
}

int
feholdexcept(fenv_t *env)
{
	env->__mxcsr = getcsr();
	setcsr((env->__mxcsr | Masks) & ~FE_ALL_EXCEPT);
	return 0;
}

int
fesetenv(const fenv_t *env)
{
	setcsr(env->__mxcsr);
	return 0;
}

int
feupdateenv(const fenv_t *env)
{
	unsigned int e;

	e = getcsr() & FE_ALL_EXCEPT;
	setcsr(env->__mxcsr);
	return feraiseexcept(e);
}
