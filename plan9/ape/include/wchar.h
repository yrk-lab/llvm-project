#ifndef __WCHAR_H
#define __WCHAR_H
#pragma lib "/$M/lib/ape/libap.a"

/*
 * What C++ needs of wchar.h without wide character support:
 * the types.  APE's multibyte functions (mblen, mbtowc, wctomb,
 * mbstowcs, wcstombs) are in stdlib.h.
 */
#include <stddef.h>

#ifndef _WINT_T
#define _WINT_T
typedef __WINT_TYPE__ wint_t;
#endif

#ifndef WEOF
#define WEOF	((wint_t)-1)
#endif

#ifndef WCHAR_MIN
#define WCHAR_MIN	__WCHAR_MIN__
#define WCHAR_MAX	__WCHAR_MAX__
#endif

typedef struct {
	int	__count;
	unsigned int	__value;
} mbstate_t;

#endif
