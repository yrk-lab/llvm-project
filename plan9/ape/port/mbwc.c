/*
 * C89's multibyte functions over port/wchar.c's UTF-8.  APE's own
 * count the terminating nul in wcstombs and take no null destination.
 */
#include <stdlib.h>
#include <wchar.h>
#include <string.h>

static mbstate_t	mbst;

int
mblen(const char *s, size_t n)
{
	return mbtowc(NULL, s, n);
}

int
mbtowc(wchar_t *pwc, const char *s, size_t n)
{
	size_t r;

	if(s == NULL){
		memset(&mbst, 0, sizeof mbst);
		return 0;	/* UTF-8 has no shift states */
	}
	r = mbrtowc(pwc, s, n, &mbst);
	if(r == (size_t)-1 || r == (size_t)-2){
		memset(&mbst, 0, sizeof mbst);
		return -1;
	}
	return r;
}

int
wctomb(char *s, wchar_t wc)
{
	size_t r;

	if(s == NULL)
		return 0;
	r = wcrtomb(s, wc, NULL);
	return r == (size_t)-1 ? -1 : (int)r;
}

size_t
mbstowcs(wchar_t *d, const char *s, size_t n)
{
	mbstate_t st;

	memset(&st, 0, sizeof st);
	return mbsrtowcs(d, &s, n, &st);
}

size_t
wcstombs(char *d, const wchar_t *s, size_t n)
{
	mbstate_t st;

	memset(&st, 0, sizeof st);
	return wcsrtombs(d, &s, n, &st);
}
