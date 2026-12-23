/*
 * The wide character functions of ISO C wchar.h and wctype.h, for
 * include/: wchar_t is a 32-bit int, as a Rune.  Classes and case
 * are libc's for runes (isalpharune, tolowerrune, ...), ctype's in
 * ASCII.  The conversions to and from numbers convert the ASCII
 * prefix of the wide string and go through the narrow functions;
 * swprintf formats in UTF-8 and converts the result.
 * wcslen and the wmem functions are in misc.c.
 */
#include <u.h>
#include <libc.h>

extern int *__errno(void);
extern vlong __cxx_strtoll(char*, char**, int);
extern uvlong __cxx_strtoull(char*, char**, int);
extern long __cxx_strtol(char*, char**, int);
extern ulong __cxx_strtoul(char*, char**, int);
extern int vsnprintf(char*, usize, char*, va_list);

#define WEOF	((uint)-1)
#define EILSEQ	84
#define ENOMEM	12

enum
{
	Calnum = 1,
	Calpha,
	Cblank,
	Ccntrl,
	Cdigit,
	Cgraph,
	Clower,
	Cprint,
	Cpunct,
	Cspace,
	Cupper,
	Cxdigit,

	Tlower = 1,
	Tupper,
};

static char *classes[] = {
	[Calnum] "alnum",
	[Calpha] "alpha",
	[Cblank] "blank",
	[Ccntrl] "cntrl",
	[Cdigit] "digit",
	[Cgraph] "graph",
	[Clower] "lower",
	[Cprint] "print",
	[Cpunct] "punct",
	[Cspace] "space",
	[Cupper] "upper",
	[Cxdigit] "xdigit",
};

int
iswalpha(uint c)
{
	if(c < 0x80)
		return c-'a' < 26 || c-'A' < 26;
	return c <= Runemax && isalpharune(c);
}

int
iswdigit(uint c)
{
	return c-'0' < 10;
}

int
iswalnum(uint c)
{
	return iswalpha(c) || iswdigit(c);
}

int
iswxdigit(uint c)
{
	return c-'0' < 10 || c-'a' < 6 || c-'A' < 6;
}

int
iswupper(uint c)
{
	if(c < 0x80)
		return c-'A' < 26;
	return c <= Runemax && isupperrune(c);
}

int
iswlower(uint c)
{
	if(c < 0x80)
		return c-'a' < 26;
	return c <= Runemax && islowerrune(c);
}

int
iswspace(uint c)
{
	if(c < 0x80)
		return c == ' ' || c-'\t' < 5;
	return c <= Runemax && isspacerune(c) && c != 0xa0 && c != 0x2007 && c != 0x202f;
}

int
iswblank(uint c)
{
	return c == ' ' || c == '\t' || c != 0x85 && c != 0x2028 && c != 0x2029 && c >= 0x80 && iswspace(c);
}

int
iswcntrl(uint c)
{
	return c < 0x20 || c-0x7f < 0x21 || c == 0x2028 || c == 0x2029;
}

int
iswprint(uint c)
{
	if(c > Runemax || c-0xd800 < 0x800 || c-0xfffe < 2)
		return 0;
	return !iswcntrl(c);
}

int
iswgraph(uint c)
{
	return iswprint(c) && !iswspace(c);
}

int
iswpunct(uint c)
{
	return iswgraph(c) && !iswalnum(c);
}

uint
towlower(uint c)
{
	if(c < 0x80)
		return c-'A' < 26 ? c+'a'-'A' : c;
	return c <= Runemax ? tolowerrune(c) : c;
}

uint
towupper(uint c)
{
	if(c < 0x80)
		return c-'a' < 26 ? c-'a'+'A' : c;
	return c <= Runemax ? toupperrune(c) : c;
}

ulong
wctype(char *name)
{
	int i;

	for(i = 1; i < nelem(classes); i++)
		if(strcmp(name, classes[i]) == 0)
			return i;
	return 0;
}

int
iswctype(uint c, ulong t)
{
	switch(t){
	case Calnum:	return iswalnum(c);
	case Calpha:	return iswalpha(c);
	case Cblank:	return iswblank(c);
	case Ccntrl:	return iswcntrl(c);
	case Cdigit:	return iswdigit(c);
	case Cgraph:	return iswgraph(c);
	case Clower:	return iswlower(c);
	case Cprint:	return iswprint(c);
	case Cpunct:	return iswpunct(c);
	case Cspace:	return iswspace(c);
	case Cupper:	return iswupper(c);
	case Cxdigit:	return iswxdigit(c);
	}
	return 0;
}

ulong
wctrans(char *name)
{
	if(strcmp(name, "tolower") == 0)
		return Tlower;
	if(strcmp(name, "toupper") == 0)
		return Tupper;
	return 0;
}

uint
towctrans(uint c, ulong t)
{
	switch(t){
	case Tlower:	return towlower(c);
	case Tupper:	return towupper(c);
	}
	return c;
}

int
wcscmp(int *s, int *t)
{
	for(; *s == *t; s++, t++)
		if(*s == 0)
			return 0;
	return *s < *t ? -1 : 1;
}

int
wcsncmp(int *s, int *t, usize n)
{
	for(; n > 0; n--, s++, t++){
		if(*s != *t)
			return *s < *t ? -1 : 1;
		if(*s == 0)
			break;
	}
	return 0;
}

int
wcscoll(int *s, int *t)
{
	return wcscmp(s, t);
}

usize
wcsxfrm(int *d, int *s, usize n)
{
	usize l;

	for(l = 0; s[l] != 0; l++)
		if(l < n)
			d[l] = s[l];
	if(l < n)
		d[l] = 0;
	return l;
}

int*
wcscpy(int *d, int *s)
{
	int *p;

	for(p = d; (*p = *s) != 0; p++, s++)
		;
	return d;
}

int*
wcsncpy(int *d, int *s, usize n)
{
	usize i;

	for(i = 0; i < n && s[i] != 0; i++)
		d[i] = s[i];
	for(; i < n; i++)
		d[i] = 0;
	return d;
}

int*
wcscat(int *d, int *s)
{
	int *p;

	for(p = d; *p != 0; p++)
		;
	wcscpy(p, s);
	return d;
}

int*
wcsncat(int *d, int *s, usize n)
{
	int *p;

	for(p = d; *p != 0; p++)
		;
	for(; n > 0 && *s != 0; n--)
		*p++ = *s++;
	*p = 0;
	return d;
}

int*
wcschr(int *s, int c)
{
	for(;; s++){
		if(*s == c)
			return s;
		if(*s == 0)
			return nil;
	}
}

int*
wcsrchr(int *s, int c)
{
	int *r;

	r = nil;
	for(;; s++){
		if(*s == c)
			r = s;
		if(*s == 0)
			return r;
	}
}

usize
wcsspn(int *s, int *set)
{
	usize n;

	for(n = 0; s[n] != 0 && wcschr(set, s[n]) != nil; n++)
		;
	return n;
}

usize
wcscspn(int *s, int *set)
{
	usize n;

	for(n = 0; s[n] != 0 && wcschr(set, s[n]) == nil; n++)
		;
	return n;
}

int*
wcspbrk(int *s, int *set)
{
	s += wcscspn(s, set);
	return *s != 0 ? s : nil;
}

int*
wcsstr(int *s, int *t)
{
	usize i;

	if(*t == 0)
		return s;
	for(; *s != 0; s++){
		for(i = 0; t[i] != 0 && s[i] == t[i]; i++)
			;
		if(t[i] == 0)
			return s;
	}
	return nil;
}

int*
wcstok(int *s, int *set, int **save)
{
	if(s == nil)
		s = *save;
	s += wcsspn(s, set);
	if(*s == 0){
		*save = s;
		return nil;
	}
	*save = s + wcscspn(s, set);
	if(**save != 0)
		*(*save)++ = 0;
	return s;
}

/*
 * the ASCII prefix of s, narrow, in a buffer of the caller's or
 * malloc's; nil when there is no memory
 */
static char*
narrow(int *s, char *buf, int nbuf)
{
	int n, i;
	char *p;

	for(n = 0; s[n] != 0 && (uint)s[n] < 0x80; n++)
		;
	p = buf;
	if(n >= nbuf && (p = malloc(n+1)) == nil){
		*__errno() = ENOMEM;
		return nil;
	}
	for(i = 0; i < n; i++)
		p[i] = s[i];
	p[n] = 0;
	return p;
}

#define WCSTO(name, type, conv)\
type \
name(int *s, int **e, int base)\
{\
	char buf[64], *p, *q;\
	type v;\
\
	if((p = narrow(s, buf, sizeof buf)) == nil){\
		if(e != nil)\
			*e = s;\
		return 0;\
	}\
	v = conv(p, &q, base);\
	if(e != nil)\
		*e = s + (q - p);\
	if(p != buf)\
		free(p);\
	return v;\
}

WCSTO(wcstol, long, __cxx_strtol)
WCSTO(wcstoul, ulong, __cxx_strtoul)
WCSTO(wcstoll, vlong, __cxx_strtoll)
WCSTO(wcstoull, uvlong, __cxx_strtoull)

double
wcstod(int *s, int **e)
{
	char buf[64], *p, *q;
	double v;

	if((p = narrow(s, buf, sizeof buf)) == nil){
		if(e != nil)
			*e = s;
		return 0;
	}
	v = strtod(p, &q);
	if(e != nil)
		*e = s + (q - p);
	if(p != buf)
		free(p);
	return v;
}

float
wcstof(int *s, int **e)
{
	return wcstod(s, e);
}

double
wcstold(int *s, int **e)
{
	return wcstod(s, e);
}

/* formats in UTF-8 (fmt's runes as UTF-8, %ls not supported) */
int
vswprintf(int *s, usize n, int *fmt, va_list ap)
{
	char *f, *b, *p;
	int i, m, len;
	Rune r;

	for(len = 0; fmt[len] != 0; len++)
		;
	f = malloc(len*UTFmax + 1);
	if(f == nil){
		*__errno() = ENOMEM;
		return -1;
	}
	p = f;
	for(i = 0; i < len; i++){
		r = fmt[i];
		p += runetochar(p, &r);
	}
	*p = 0;
	m = vsnprintf(nil, 0, f, ap);
	b = nil;
	if(m >= 0 && (b = malloc(m+1)) != nil)
		vsnprintf(b, m+1, f, ap);
	free(f);
	if(b == nil)
		return -1;
	i = 0;
	for(p = b; *p != 0 && i+1 < n; i++){
		p += chartorune(&r, p);
		s[i] = r;
	}
	if(n > 0)
		s[i] = 0;
	m = *p == 0 ? i : -1;
	free(b);
	return m;
}

int
swprintf(int *s, usize n, int *fmt, ...)
{
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = vswprintf(s, n, fmt, ap);
	va_end(ap);
	return r;
}

/*
 * Wide characters on a FILE, in UTF-8 (stdio.c's byte calls).  Only
 * one byte can be pushed back, so ungetwc takes ASCII only.
 */
typedef struct FILE FILE;
extern int fgetc(FILE*);
extern int ungetc(int, FILE*);
extern int fputc(int, FILE*);

uint
fgetwc(FILE *f)
{
	char b[UTFmax];
	Rune r;
	int c, n;

	for(n = 0; n < UTFmax; n++){
		c = fgetc(f);
		if(c < 0)
			return WEOF;
		b[n] = c;
		if(fullrune(b, n+1)){
			chartorune(&r, b);
			return r;
		}
	}
	*__errno() = EILSEQ;
	return WEOF;
}

uint
getwc(FILE *f)
{
	return fgetwc(f);
}

uint
ungetwc(uint c, FILE *f)
{
	if(c >= 0x80 || ungetc(c, f) < 0)
		return WEOF;
	return c;
}

uint
fputwc(uint c, FILE *f)
{
	char b[UTFmax];
	Rune r;
	int i, n;

	r = c;
	n = runetochar(b, &r);
	for(i = 0; i < n; i++)
		if(fputc((uchar)b[i], f) < 0)
			return WEOF;
	return c;
}

uint
putwc(uint c, FILE *f)
{
	return fputwc(c, f);
}
