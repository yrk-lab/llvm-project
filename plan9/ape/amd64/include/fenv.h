#ifndef __FENV_H
#define __FENV_H
#pragma lib "/$M/lib/ape/libap.a"

/*
 * C99 floating-point environment for amd64, where Plan 9 does all
 * floating point in SSE: the MXCSR register (amd64/fenv.c).  Plan 9
 * starts a process with the invalid, divide by zero and overflow
 * traps enabled; _callmain masks them, as C99 and POSIX programs
 * expect, and FE_DFL_ENV has them masked.
 */
#define FE_INVALID	0x01
#define FE_DIVBYZERO	0x04
#define FE_OVERFLOW	0x08
#define FE_UNDERFLOW	0x10
#define FE_INEXACT	0x20
#define FE_ALL_EXCEPT	0x3d

#define FE_TONEAREST	0x0000
#define FE_DOWNWARD	0x2000
#define FE_UPWARD	0x4000
#define FE_TOWARDZERO	0x6000

typedef unsigned int fexcept_t;
typedef struct {
	unsigned int	__mxcsr;
} fenv_t;

extern const fenv_t __fe_dfl_env;
#define FE_DFL_ENV	(&__fe_dfl_env)

#ifdef __cplusplus
extern "C" {
#endif

extern int feclearexcept(int);
extern int fegetexceptflag(fexcept_t *, int);
extern int feraiseexcept(int);
extern int fesetexceptflag(const fexcept_t *, int);
extern int fetestexcept(int);
extern int fegetround(void);
extern int fesetround(int);
extern int fegetenv(fenv_t *);
extern int feholdexcept(fenv_t *);
extern int fesetenv(const fenv_t *);
extern int feupdateenv(const fenv_t *);

#ifdef __cplusplus
}
#endif

#endif
