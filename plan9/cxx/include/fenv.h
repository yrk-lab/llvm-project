/* ISO C fenv.h: the default environment only */
#ifndef __CXX_FENV_H
#define __CXX_FENV_H

#define FE_TONEAREST	0
#define FE_ALL_EXCEPT	0

#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned long	fenv_t;
typedef unsigned long	fexcept_t;
int	feclearexcept(int);
int	fegetexceptflag(fexcept_t*, int);
int	feraiseexcept(int);
int	fesetexceptflag(const fexcept_t*, int);
int	fetestexcept(int);
int	fegetround(void);
int	fesetround(int);
int	fegetenv(fenv_t*);
int	feholdexcept(fenv_t*);
int	fesetenv(const fenv_t*);
int	feupdateenv(const fenv_t*);
#ifdef __cplusplus
}
#endif

#endif
