/*
 * ISO C stdlib.h over the native libc.  Where libc has the function
 * the declaration is libc's; the rest are in rt/.
 */
#ifndef __CXX_STDLIB_H
#define __CXX_STDLIB_H
#include <stddef.h>

#define EXIT_SUCCESS	0
#define EXIT_FAILURE	1
#define RAND_MAX	0x7fff	/* libc's rand is lrand()&0x7fff */
#define MB_CUR_MAX	4		/* UTFmax */

#ifdef __cplusplus
extern "C" {
#endif
typedef struct { int quot, rem; } div_t;
typedef struct { long quot, rem; } ldiv_t;
typedef struct { long long quot, rem; } lldiv_t;

void*	malloc(size_t) __asm__("__cxx_malloc");
void*	calloc(size_t, size_t) __asm__("__cxx_calloc");
void*	realloc(void*, size_t) __asm__("__cxx_realloc");
void	free(void*);
void*	aligned_alloc(size_t, size_t);
int	posix_memalign(void**, size_t, size_t);	/* rt/memalign.c */
__attribute__((__noreturn__)) void	abort(void);
int	atexit(void(*)(void));
int	at_quick_exit(void(*)(void));
__attribute__((__noreturn__)) void	exit(int);		/* rt/exit.c */
__attribute__((__noreturn__)) void	_Exit(int);
__attribute__((__noreturn__)) void	quick_exit(int);
char*	getenv(const char*);
int	system(const char*);
unsigned int	arc4random(void);	/* rt/stdlib.c: truerand(2) */
double	atof(const char*);
int	atoi(const char*);
long	atol(const char*);
long long	atoll(const char*);
/*
 * The native strtol and friends saturate on overflow but leave errno
 * alone; the ISO ones, which set ERANGE, are rt/strto.c's.  The native
 * malloc's size is 32 bits: rt/memalign.c's refuse a larger one.
 */
double	strtod(const char*, char**);
float	strtof(const char*, char**);
long double	strtold(const char*, char**);
long	strtol(const char*, char**, int) __asm__("__cxx_strtol");
long long	strtoll(const char*, char**, int) __asm__("__cxx_strtoll");
unsigned long	strtoul(const char*, char**, int) __asm__("__cxx_strtoul");
unsigned long long	strtoull(const char*, char**, int) __asm__("__cxx_strtoull");
int	rand(void);
void	srand(unsigned);
void*	bsearch(const void*, const void*, size_t, size_t, int(*)(const void*, const void*));
void	qsort(void*, size_t, size_t, int(*)(const void*, const void*));
int	abs(int);
long	labs(long);
long long	llabs(long long);
div_t	div(int, int);
ldiv_t	ldiv(long, long);
lldiv_t	lldiv(long long, long long);
int	mblen(const char*, size_t);
int	mbtowc(wchar_t*, const char*, size_t);
int	wctomb(char*, wchar_t);
size_t	mbstowcs(wchar_t*, const char*, size_t);
size_t	wcstombs(char*, const wchar_t*, size_t);
char*	realpath(const char*, char*);	/* POSIX, rt/posix.c */
int	mkstemp(char*);	/* POSIX (rt/posix.c) */
#ifdef __cplusplus
}
#endif

#endif
