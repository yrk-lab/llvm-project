/*
 * ISO C wchar.h without the wide stream functions (libc++ is built
 * without localization, so without iostreams): mbstate_t, the
 * multibyte conversions, the wcs and wmem functions, the numeric
 * conversions and swprintf (rt/misc.c, rt/wchar.c).  wchar_t is a
 * 32-bit int, as a Rune.
 */
#ifndef __CXX_WCHAR_H
#define __CXX_WCHAR_H
#include <stddef.h>
#include <uchar.h>
#include <stdarg.h>

#define WEOF	((wint_t)-1)
#define WCHAR_MIN	(-2147483647-1)
#define WCHAR_MAX	2147483647

#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned int wint_t;
struct tm;
size_t	mbrlen(const char*, size_t, mbstate_t*);
size_t	mbrtowc(wchar_t*, const char*, size_t, mbstate_t*);
size_t	wcrtomb(char*, wchar_t, mbstate_t*);
int	mbsinit(const mbstate_t*);
size_t	mbsrtowcs(wchar_t*, const char**, size_t, mbstate_t*);
size_t	wcsrtombs(char*, const wchar_t**, size_t, mbstate_t*);
size_t	mbsnrtowcs(wchar_t*, const char**, size_t, size_t, mbstate_t*);
size_t	wcsnrtombs(char*, const wchar_t**, size_t, size_t, mbstate_t*);
wint_t	btowc(int);
wint_t	fgetwc(struct FILE*);
wint_t	getwc(struct FILE*);
wint_t	ungetwc(wint_t, struct FILE*);
wint_t	fputwc(wchar_t, struct FILE*);
wint_t	putwc(wchar_t, struct FILE*);
int	wctob(wint_t);
size_t	wcslen(const wchar_t*);
wchar_t*	wmemcpy(wchar_t*, const wchar_t*, size_t);
wchar_t*	wmemmove(wchar_t*, const wchar_t*, size_t);
wchar_t*	wmemset(wchar_t*, wchar_t, size_t);
int	wmemcmp(const wchar_t*, const wchar_t*, size_t);
wchar_t*	wmemchr(const wchar_t*, wchar_t, size_t);
int	wcscmp(const wchar_t*, const wchar_t*);
int	wcsncmp(const wchar_t*, const wchar_t*, size_t);
int	wcscoll(const wchar_t*, const wchar_t*);
size_t	wcsxfrm(wchar_t*, const wchar_t*, size_t);
wchar_t*	wcscpy(wchar_t*, const wchar_t*);
wchar_t*	wcsncpy(wchar_t*, const wchar_t*, size_t);
wchar_t*	wcscat(wchar_t*, const wchar_t*);
wchar_t*	wcsncat(wchar_t*, const wchar_t*, size_t);
size_t	wcsspn(const wchar_t*, const wchar_t*);
size_t	wcscspn(const wchar_t*, const wchar_t*);
wchar_t*	wcstok(wchar_t*, const wchar_t*, wchar_t**);
long	wcstol(const wchar_t*, wchar_t**, int);
unsigned long	wcstoul(const wchar_t*, wchar_t**, int);
long long	wcstoll(const wchar_t*, wchar_t**, int);
unsigned long long	wcstoull(const wchar_t*, wchar_t**, int);
float	wcstof(const wchar_t*, wchar_t**);
double	wcstod(const wchar_t*, wchar_t**);
long double	wcstold(const wchar_t*, wchar_t**);
int	swprintf(wchar_t*, size_t, const wchar_t*, ...);
int	vswprintf(wchar_t*, size_t, const wchar_t*, va_list);
wchar_t*	wcschr(const wchar_t*, wchar_t);
wchar_t*	wcsrchr(const wchar_t*, wchar_t);
wchar_t*	wcspbrk(const wchar_t*, const wchar_t*);
wchar_t*	wcsstr(const wchar_t*, const wchar_t*);
#ifdef __cplusplus
}
#endif

#endif
