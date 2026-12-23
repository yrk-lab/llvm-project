/*
 * ISO C ctype.h.  Plan 9's ctype.h has only macros; the C++
 * library undefines them and calls functions, which are in rt/.
 */
#ifndef __CXX_CTYPE_H
#define __CXX_CTYPE_H

#ifdef __cplusplus
extern "C" {
#endif
int	isalnum(int);
int	isalpha(int);
int	isblank(int);
int	iscntrl(int);
int	isdigit(int);
int	isgraph(int);
int	islower(int);
int	isprint(int);
int	ispunct(int);
int	isspace(int);
int	isupper(int);
int	isxdigit(int);
int	tolower(int);
int	toupper(int);
#ifdef __cplusplus
}
#endif
/* POSIX, for libc++'s default rune table */
#ifdef __cplusplus
inline int isascii(int c) { return (c & ~0x7f) == 0; }
#else
#define isascii(c)	(((c) & ~0x7f) == 0)
#endif

#endif
