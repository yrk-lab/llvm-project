/*
 * Wide strings: wchar_t holds a Unicode code point, the multibyte
 * form is UTF-8.  The conversions keep a partial sequence in the
 * mbstate_t: __count bytes still wanted, __value the bits so far.
 */
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <time.h>

#define BAD	((size_t)-1)
#define SHORT	((size_t)-2)
#define MAXRUNE	0x10FFFF

static mbstate_t	internal;

wint_t
btowc(int c)
{
	if(c == EOF || (c & ~0x7F) != 0)
		return WEOF;
	return c;
}

int
wctob(wint_t c)
{
	return c < 0x80 ? (int)c : EOF;
}

int
mbsinit(const mbstate_t *ps)
{
	return ps == NULL || ps->__count == 0;
}

/* how many continuation bytes a leading byte wants, -1 if none can follow */
static int
lead(int c, unsigned int *v)
{
	if(c < 0x80){
		*v = c;
		return 0;
	}
	if(c >= 0xC2 && c <= 0xDF){
		*v = c & 0x1F;
		return 1;
	}
	if(c >= 0xE0 && c <= 0xEF){
		*v = c & 0x0F;
		return 2;
	}
	if(c >= 0xF0 && c <= 0xF4){
		*v = c & 0x07;
		return 3;
	}
	return -1;
}

size_t
mbrtowc(wchar_t *pwc, const char *s, size_t n, mbstate_t *ps)
{
	int want, c;
	unsigned int v;
	size_t i, total;

	if(ps == NULL)
		ps = &internal;
	if(s == NULL){
		pwc = NULL;
		s = "";
		n = 1;
	}
	i = 0;
	if(ps->__count == 0){
		if(n == 0)
			return SHORT;
		want = lead(s[0] & 0xFF, &v);
		if(want < 0)
			goto bad;
		i = 1;
		total = want + 1;
	}else{
		want = ps->__count & 0xF;
		total = ps->__count >> 4;
		v = ps->__value;
	}
	for(; want > 0; want--){
		if(i >= n){
			ps->__count = total<<4 | want;
			ps->__value = v;
			return SHORT;
		}
		c = s[i++] & 0xFF;
		if((c & 0xC0) != 0x80)
			goto bad;
		v = v<<6 | (c & 0x3F);
		/* the shortest form only, and no surrogates */
		if(total == 3 && want == 2 && (v < 0x20 || (v >= 0x360 && v < 0x380)))
			goto bad;
		if(total == 4 && want == 3 && (v < 0x10 || v > 0x10F))
			goto bad;
	}
	ps->__count = 0;
	ps->__value = 0;
	if(pwc != NULL)
		*pwc = v;
	return v == 0 ? 0 : i;
bad:
	ps->__count = 0;
	ps->__value = 0;
	errno = EILSEQ;
	return BAD;
}

size_t
mbrlen(const char *s, size_t n, mbstate_t *ps)
{
	static mbstate_t mine;

	return mbrtowc(NULL, s, n, ps != NULL ? ps : &mine);
}

/* UTF-8 of c into s, which has room for MB_LEN_MAX bytes */
static size_t
encode(char *s, unsigned long c)
{
	if(c < 0x80){
		s[0] = c;
		return 1;
	}
	if(c < 0x800){
		s[0] = 0xC0 | c>>6;
		s[1] = 0x80 | (c & 0x3F);
		return 2;
	}
	if(c < 0x10000){
		if(c >= 0xD800 && c < 0xE000)
			return BAD;
		s[0] = 0xE0 | c>>12;
		s[1] = 0x80 | (c>>6 & 0x3F);
		s[2] = 0x80 | (c & 0x3F);
		return 3;
	}
	if(c <= MAXRUNE){
		s[0] = 0xF0 | c>>18;
		s[1] = 0x80 | (c>>12 & 0x3F);
		s[2] = 0x80 | (c>>6 & 0x3F);
		s[3] = 0x80 | (c & 0x3F);
		return 4;
	}
	return BAD;
}

size_t
wcrtomb(char *s, wchar_t wc, mbstate_t *ps)
{
	char buf[MB_LEN_MAX];
	size_t n;

	if(ps == NULL)
		ps = &internal;
	if(s == NULL){
		s = buf;
		wc = 0;
	}
	ps->__count = 0;
	n = encode(s, (unsigned long)wc);
	if(n == BAD)
		errno = EILSEQ;
	return n;
}

size_t
mbsnrtowcs(wchar_t *dst, const char **src, size_t nms, size_t len, mbstate_t *ps)
{
	const char *s;
	size_t n, r;
	wchar_t wc;

	if(ps == NULL)
		ps = &internal;
	s = *src;
	for(n = 0; dst == NULL || n < len; n++){
		r = mbrtowc(&wc, s, nms, ps);
		if(r == BAD){
			if(dst != NULL)
				*src = s;
			return BAD;
		}
		if(r == SHORT){
			/* the input ran out inside a character */
			s += nms;
			break;
		}
		if(dst != NULL)
			dst[n] = wc;
		if(r == 0){
			if(dst != NULL)
				*src = NULL;
			return n;
		}
		s += r;
		nms -= r;
	}
	if(dst != NULL)
		*src = s;
	return n;
}

size_t
mbsrtowcs(wchar_t *dst, const char **src, size_t len, mbstate_t *ps)
{
	return mbsnrtowcs(dst, src, (size_t)-1, len, ps);
}

size_t
wcsnrtombs(char *dst, const wchar_t **src, size_t nwc, size_t len, mbstate_t *ps)
{
	const wchar_t *w;
	char buf[MB_LEN_MAX];
	size_t n, r;

	if(ps == NULL)
		ps = &internal;
	w = *src;
	for(n = 0; nwc > 0; nwc--, w++){
		if(*w == 0){
			if(dst != NULL){
				if(n >= len)
					break;
				dst[n] = 0;
				*src = NULL;
			}
			return n;
		}
		r = encode(buf, (unsigned long)*w);
		if(r == BAD){
			if(dst != NULL)
				*src = w;
			errno = EILSEQ;
			return BAD;
		}
		if(dst != NULL){
			if(n + r > len)
				break;
			memcpy(dst+n, buf, r);
		}
		n += r;
	}
	if(dst != NULL)
		*src = w;
	return n;
}

size_t
wcsrtombs(char *dst, const wchar_t **src, size_t len, mbstate_t *ps)
{
	return wcsnrtombs(dst, src, (size_t)-1, len, ps);
}

size_t
wcslen(const wchar_t *s)
{
	const wchar_t *p;

	for(p = s; *p; p++)
		;
	return p - s;
}

size_t
wcsnlen(const wchar_t *s, size_t n)
{
	size_t i;

	for(i = 0; i < n && s[i]; i++)
		;
	return i;
}

wchar_t *
wcscpy(wchar_t *d, const wchar_t *s)
{
	wchar_t *p;

	for(p = d; (*p = *s) != 0; p++, s++)
		;
	return d;
}

wchar_t *
wcsncpy(wchar_t *d, const wchar_t *s, size_t n)
{
	size_t i;

	for(i = 0; i < n && s[i]; i++)
		d[i] = s[i];
	for(; i < n; i++)
		d[i] = 0;
	return d;
}

wchar_t *
wcscat(wchar_t *d, const wchar_t *s)
{
	wcscpy(d + wcslen(d), s);
	return d;
}

wchar_t *
wcsncat(wchar_t *d, const wchar_t *s, size_t n)
{
	wchar_t *p;

	p = d + wcslen(d);
	while(n-- > 0 && *s)
		*p++ = *s++;
	*p = 0;
	return d;
}

/* wchar_t is unsigned here, so plain comparison orders code points */
int
wcscmp(const wchar_t *a, const wchar_t *b)
{
	for(; *a == *b; a++, b++)
		if(*a == 0)
			return 0;
	return *a < *b ? -1 : 1;
}

int
wcsncmp(const wchar_t *a, const wchar_t *b, size_t n)
{
	for(; n > 0; n--, a++, b++){
		if(*a != *b)
			return *a < *b ? -1 : 1;
		if(*a == 0)
			break;
	}
	return 0;
}

/* the one locale collates by code point */
int
wcscoll(const wchar_t *a, const wchar_t *b)
{
	return wcscmp(a, b);
}

size_t
wcsxfrm(wchar_t *d, const wchar_t *s, size_t n)
{
	size_t len;

	len = wcslen(s);
	if(len < n)
		wcscpy(d, s);
	return len;
}

int
wcscoll_l(const wchar_t *a, const wchar_t *b, locale_t l)
{
	return wcscoll(a, b);
}

size_t
wcsxfrm_l(wchar_t *d, const wchar_t *s, size_t n, locale_t l)
{
	return wcsxfrm(d, s, n);
}

wchar_t *
wcschr(const wchar_t *s, wchar_t c)
{
	for(;; s++){
		if(*s == c)
			return (wchar_t*)s;
		if(*s == 0)
			return NULL;
	}
}

wchar_t *
wcsrchr(const wchar_t *s, wchar_t c)
{
	const wchar_t *r;

	r = NULL;
	for(;; s++){
		if(*s == c)
			r = s;
		if(*s == 0)
			return (wchar_t*)r;
	}
}

size_t
wcsspn(const wchar_t *s, const wchar_t *set)
{
	size_t i;

	for(i = 0; s[i] && wcschr(set, s[i]) != NULL; i++)
		;
	return i;
}

size_t
wcscspn(const wchar_t *s, const wchar_t *set)
{
	size_t i;

	for(i = 0; s[i] && wcschr(set, s[i]) == NULL; i++)
		;
	return i;
}

wchar_t *
wcspbrk(const wchar_t *s, const wchar_t *set)
{
	s += wcscspn(s, set);
	return *s ? (wchar_t*)s : NULL;
}

wchar_t *
wcsstr(const wchar_t *s, const wchar_t *t)
{
	size_t n;

	n = wcslen(t);
	for(; *s; s++)
		if(wmemcmp(s, t, n) == 0)
			return (wchar_t*)s;
	return n == 0 ? (wchar_t*)s : NULL;
}

wchar_t *
wcstok(wchar_t *s, const wchar_t *sep, wchar_t **last)
{
	wchar_t *t;

	if(s == NULL)
		s = *last;
	if(s == NULL)
		return NULL;
	s += wcsspn(s, sep);
	if(*s == 0){
		*last = NULL;
		return NULL;
	}
	t = s + wcscspn(s, sep);
	if(*t){
		*t = 0;
		*last = t+1;
	}else
		*last = NULL;
	return s;
}

wchar_t *
wcsdup(const wchar_t *s)
{
	wchar_t *d;
	size_t n;

	n = wcslen(s) + 1;
	d = malloc(n * sizeof *d);
	if(d != NULL)
		wmemcpy(d, s, n);
	return d;
}

wchar_t *
wmemchr(const wchar_t *s, wchar_t c, size_t n)
{
	for(; n > 0; n--, s++)
		if(*s == c)
			return (wchar_t*)s;
	return NULL;
}

int
wmemcmp(const wchar_t *a, const wchar_t *b, size_t n)
{
	for(; n > 0; n--, a++, b++)
		if(*a != *b)
			return *a < *b ? -1 : 1;
	return 0;
}

wchar_t *
wmemcpy(wchar_t *d, const wchar_t *s, size_t n)
{
	return memcpy(d, s, n * sizeof *d);
}

wchar_t *
wmemmove(wchar_t *d, const wchar_t *s, size_t n)
{
	return memmove(d, s, n * sizeof *d);
}

wchar_t *
wmemset(wchar_t *d, wchar_t c, size_t n)
{
	size_t i;

	for(i = 0; i < n; i++)
		d[i] = c;
	return d;
}

/*
 * Columns on a terminal: 0 for combining marks, 2 for the East Asian
 * wide blocks, -1 for controls.
 */
int
wcwidth(wchar_t c)
{
	if(c == 0)
		return 0;
	if(c < 0x20 || (c >= 0x7F && c < 0xA0))
		return -1;
	if((c >= 0x300 && c < 0x370) || (c >= 0x1AB0 && c < 0x1B00)
	|| (c >= 0x1DC0 && c < 0x1E00) || (c >= 0x20D0 && c < 0x2100)
	|| (c >= 0xFE20 && c < 0xFE30) || c == 0x200B)
		return 0;
	if((c >= 0x1100 && c < 0x1160) || (c >= 0x2E80 && c < 0xA4D0 && c != 0x303F)
	|| (c >= 0xAC00 && c < 0xD7A4) || (c >= 0xF900 && c < 0xFB00)
	|| (c >= 0xFE30 && c < 0xFE70) || (c >= 0xFF00 && c < 0xFF61)
	|| (c >= 0xFFE0 && c < 0xFFE7) || (c >= 0x1F300 && c < 0x1F650)
	|| (c >= 0x1F900 && c < 0x1FA00) || (c >= 0x20000 && c < 0x40000))
		return 2;
	if(c > MAXRUNE)
		return -1;
	return 1;
}

int
wcswidth(const wchar_t *s, size_t n)
{
	int w, k;

	w = 0;
	for(; n > 0 && *s; n--, s++){
		k = wcwidth(*s);
		if(k < 0)
			return -1;
		w += k;
	}
	return w;
}

/*
 * Numbers are ASCII: copy the ASCII prefix to a byte string, convert
 * that, and count the characters used.
 */
static char *
narrow(const wchar_t *s, char *buf, size_t n)
{
	size_t i;

	for(i = 0; i < n-1 && s[i] != 0 && s[i] < 0x80; i++)
		buf[i] = s[i];
	buf[i] = 0;
	return buf;
}

#define NUMBUF	512

#define STRTO(name, type, conv)						\
type									\
name(const wchar_t *s, wchar_t **end)					\
{									\
	char buf[NUMBUF], *e;						\
	type v;								\
									\
	v = conv(narrow(s, buf, sizeof buf), &e);			\
	if(end != NULL)							\
		*end = (wchar_t*)s + (e - buf);				\
	return v;							\
}

#define STRTOI(name, type, conv)					\
type									\
name(const wchar_t *s, wchar_t **end, int base)			\
{									\
	char buf[NUMBUF], *e;						\
	type v;								\
									\
	v = conv(narrow(s, buf, sizeof buf), &e, base);			\
	if(end != NULL)							\
		*end = (wchar_t*)s + (e - buf);				\
	return v;							\
}

STRTO(wcstod, double, strtod)
STRTO(wcstof, float, strtof)
STRTO(wcstold, long double, strtold)
STRTOI(wcstol, long, strtol)
STRTOI(wcstoll, long long, strtoll)
STRTOI(wcstoul, unsigned long, strtoul)
STRTOI(wcstoull, unsigned long long, strtoull)

/* a wide string as a malloc'd UTF-8 string */
char *
_wcstoutf(const wchar_t *w)
{
	const wchar_t *p;
	size_t n;
	char *s;

	p = w;
	n = wcsrtombs(NULL, &p, 0, NULL);
	if(n == BAD)
		return NULL;
	s = malloc(n+1);
	if(s == NULL)
		return NULL;
	p = w;
	wcsrtombs(s, &p, n+1, NULL);
	return s;
}

/* UTF-8 s into at most n wide characters at w, nul included; -1 if it does not fit */
long
_utftowcs(wchar_t *w, const char *s, size_t n)
{
	const char *p;
	size_t r;

	p = s;
	r = mbsrtowcs(w, &p, n, NULL);
	if(r == BAD || p != NULL)
		return -1;
	return r;
}

size_t
wcsftime(wchar_t *w, size_t n, const wchar_t *fmt, const struct tm *tm)
{
	char *f, *buf;
	size_t len, size;
	long r;

	f = _wcstoutf(fmt);
	if(f == NULL)
		return 0;
	size = n*MB_LEN_MAX + 1;
	buf = malloc(size);
	if(buf == NULL){
		free(f);
		return 0;
	}
	len = strftime(buf, size, f, tm);
	r = -1;
	if(len > 0 || *f == 0)
		r = _utftowcs(w, buf, n);
	free(f);
	free(buf);
	return r < 0 ? 0 : r;
}
