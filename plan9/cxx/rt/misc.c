/*
 * The rest of the ISO C library for the include/ headers: assert,
 * signal, fenv, inttypes, and the restartable multibyte functions
 * of uchar.h and wchar.h.  Multibyte is UTF-8; wchar_t is a 32-bit
 * int, as a Rune, char16_t UTF-16.
 */
#include <u.h>
#include <libc.h>

extern vlong __cxx_strtoll(char*, char**, int);
extern uvlong __cxx_strtoull(char*, char**, int);

typedef struct Mbstate Mbstate;
typedef struct Imaxdiv Imaxdiv;
typedef void (*Sigfn)(int);

/* mbstate_t of include/uchar.h */
struct Mbstate
{
	int	n;		/* bytes held; -1 a low, -2 a high surrogate */
	char	b[4];
};

struct Imaxdiv
{
	vlong	quot;
	vlong	rem;
};

enum
{
	EOF	= -1,
	EILSEQ	= 84,
	SIGABRT	= 6,
	Nsig	= 32,
	Low	= -1,		/* Mbstate.n */
	High	= -2,
};

#define	WEOF	((uint)~0)
#define	SIGDFL	((Sigfn)0)
#define	SIGIGN	((Sigfn)1)
#define	SIGERR	((Sigfn)-1)

extern int	*__errno(void);

void
__assert_fail(char *e, char *file, int line)
{
	fprint(2, "%s:%d: assertion failed: %s\n", file, line, e);
	abort();
}

/*
 * signal and raise: Plan 9 has notes, not signals, so a handler
 * runs only when raise calls it.
 */
static Sigfn	handlers[Nsig];

Sigfn
signal(int sig, Sigfn f)
{
	Sigfn old;

	if(sig <= 0 || sig >= Nsig || f == SIGERR)
		return SIGERR;
	old = handlers[sig];
	handlers[sig] = f;
	return old;
}

int
raise(int sig)
{
	char buf[32];
	Sigfn f;

	if(sig <= 0 || sig >= Nsig)
		return -1;
	f = handlers[sig];
	if(f == SIGIGN)
		return 0;
	if(f == SIGDFL){
		if(sig == SIGABRT)
			abort();
		snprint(buf, sizeof buf, "signal %d", sig);
		_exits(buf);
	}
	handlers[sig] = SIGDFL;
	(*f)(sig);
	return 0;
}

/* fenv.h: round to nearest, no exceptions */
int feclearexcept(int) { return 0; }
int fegetexceptflag(ulong *f, int) { *f = 0; return 0; }
int feraiseexcept(int) { return 0; }
int fesetexceptflag(ulong*, int) { return 0; }
int fetestexcept(int) { return 0; }
int fegetround(void) { return 0; }
int fesetround(int r) { return r == 0 ? 0 : -1; }
int fegetenv(ulong *e) { *e = 0; return 0; }
int feholdexcept(ulong *e) { *e = 0; return 0; }
int fesetenv(ulong*) { return 0; }
int feupdateenv(ulong*) { return 0; }

/* inttypes.h: intmax_t is long long */
vlong
imaxabs(vlong n)
{
	return n < 0 ? -n : n;
}

Imaxdiv
imaxdiv(vlong a, vlong b)
{
	Imaxdiv d;

	d.quot = a / b;
	d.rem = a % b;
	return d;
}

vlong
strtoimax(char *s, char **end, int base)
{
	return __cxx_strtoll(s, end, base);
}

uvlong
strtoumax(char *s, char **end, int base)
{
	return __cxx_strtoull(s, end, base);
}

/*
 * One character from the bytes held in ps and those of s, at most
 * n of them; the number of bytes taken from s, (usize)-2 for an
 * incomplete character, kept in ps, or (usize)-1 with EILSEQ.
 */
static usize
mbrune(Rune *r, char *s, usize n, Mbstate *ps)
{
	char buf[UTFmax];
	int have, old, k;
	usize take;

	old = ps->n;
	if(old < 0 || old >= UTFmax)
		goto bad;
	memmove(buf, ps->b, old);
	have = old;
	for(take = 0; have < UTFmax && take < n; ){
		buf[have++] = s[take++];
		if(fullrune(buf, have) || buf[have-1] == 0)
			break;
	}
	/* a continuation byte or one that starts no character */
	if(have > 0 && ((uchar)buf[0] >= 0x80 && (uchar)buf[0] < 0xC2 || (uchar)buf[0] >= 0xF5))
		goto bad;
	if(!fullrune(buf, have)){
		if(have < UTFmax && take == n && (have == 0 || buf[have-1] != 0)){
			memmove(ps->b, buf, have);
			ps->n = have;
			return (usize)-2;
		}
		goto bad;
	}
	k = chartorune(r, buf);
	if(*r == Runeerror && k == 1)
		goto bad;
	ps->n = 0;
	if(*r == 0)
		return 0;
	return k - old;

bad:
	ps->n = 0;
	*__errno() = EILSEQ;
	return (usize)-1;
}

usize
mbrtowc(int *wc, char *s, usize n, Mbstate *ps)
{
	static Mbstate state;
	Rune r;
	usize k;

	if(ps == nil)
		ps = &state;
	if(s == nil){
		s = "";
		n = 1;
		wc = nil;
	}
	k = mbrune(&r, s, n, ps);
	if(wc != nil && k != (usize)-1 && k != (usize)-2)
		*wc = r;
	return k;
}

usize
mbrlen(char *s, usize n, Mbstate *ps)
{
	static Mbstate state;

	if(ps == nil)
		ps = &state;
	return mbrtowc(nil, s, n, ps);
}

usize
mbrtoc32(uint *c, char *s, usize n, Mbstate *ps)
{
	static Mbstate state;

	if(ps == nil)
		ps = &state;
	return mbrtowc((int*)c, s, n, ps);
}

usize
mbrtoc16(ushort *c, char *s, usize n, Mbstate *ps)
{
	static Mbstate state;
	Rune r;
	usize k;

	if(ps == nil)
		ps = &state;
	if(ps->n == Low){
		/* the second half of a surrogate pair */
		if(c != nil)
			*c = (uchar)ps->b[0] | (uchar)ps->b[1]<<8;
		ps->n = 0;
		return (usize)-3;
	}
	if(s == nil){
		s = "";
		n = 1;
		c = nil;
	}
	k = mbrune(&r, s, n, ps);
	if(k == (usize)-1 || k == (usize)-2)
		return k;
	if(r > 0xFFFF){
		r -= 0x10000;
		ps->b[0] = 0xDC00 + (r & 0x3FF);
		ps->b[1] = (0xDC00 + (r & 0x3FF)) >> 8;
		ps->n = Low;
		r = 0xD800 + (r >> 10);
	}
	if(c != nil)
		*c = r;
	return k;
}

usize
wcrtomb(char *s, int wc, Mbstate *ps)
{
	Rune r;

	if(ps != nil && s == nil)
		ps->n = 0;
	if(s == nil)
		return 1;
	if(wc < 0 || wc > Runemax || (wc >= 0xD800 && wc < 0xE000)){
		*__errno() = EILSEQ;
		return (usize)-1;
	}
	r = wc;
	return runetochar(s, &r);
}

usize
c32rtomb(char *s, uint c, Mbstate *ps)
{
	return wcrtomb(s, c, ps);
}

usize
c16rtomb(char *s, ushort c, Mbstate *ps)
{
	static Mbstate state;
	int hi;

	if(ps == nil)
		ps = &state;
	if(s == nil){
		ps->n = 0;
		return 1;
	}
	if(c >= 0xD800 && c < 0xDC00){
		if(ps->n != 0)
			goto bad;
		ps->b[0] = c;
		ps->b[1] = c >> 8;
		ps->n = High;
		return 0;
	}
	if(c >= 0xDC00 && c < 0xE000){
		if(ps->n != High)
			goto bad;
		hi = (uchar)ps->b[0] | (uchar)ps->b[1]<<8;
		ps->n = 0;
		return wcrtomb(s, 0x10000 + ((hi - 0xD800) << 10) + (c - 0xDC00), nil);
	}
	if(ps->n != 0)
		goto bad;
	return wcrtomb(s, c, nil);

bad:
	ps->n = 0;
	*__errno() = EILSEQ;
	return (usize)-1;
}

int
mbsinit(Mbstate *ps)
{
	return ps == nil || ps->n == 0;
}

usize
mbsrtowcs(int *dst, char **src, usize len, Mbstate *ps)
{
	static Mbstate state;
	char *s;
	usize i, k;
	int wc;

	if(ps == nil)
		ps = &state;
	s = *src;
	for(i = 0; dst == nil || i < len; i++){
		k = mbrtowc(&wc, s, UTFmax, ps);
		if(k == (usize)-1 || k == (usize)-2){
			if(dst != nil)
				*src = s;
			*__errno() = EILSEQ;
			return (usize)-1;
		}
		if(k == 0){
			if(dst != nil){
				dst[i] = 0;
				*src = nil;
			}
			return i;
		}
		if(dst != nil)
			dst[i] = wc;
		s += k;
	}
	*src = s;
	return i;
}

usize
wcsrtombs(char *dst, int **src, usize len, Mbstate *ps)
{
	char b[UTFmax];
	int *p;
	usize n, k;

	USED(ps);
	n = 0;
	for(p = *src; ; p++){
		if(*p == 0){
			if(dst != nil){
				if(n >= len){
					*src = p;
					return n;
				}
				dst[n] = 0;
				*src = nil;
			}
			return n;
		}
		k = wcrtomb(b, *p, nil);
		if(k == (usize)-1){
			if(dst != nil)
				*src = p;
			return k;
		}
		if(dst != nil){
			if(n+k > len){
				*src = p;
				return n;
			}
			memmove(dst+n, b, k);
		}
		n += k;
	}
}

/* mbsrtowcs reading at most nms bytes of src (POSIX 2008) */
usize
mbsnrtowcs(int *dst, char **src, usize nms, usize len, Mbstate *ps)
{
	static Mbstate state;
	char *s, *e;
	usize i, k;
	int wc;

	if(ps == nil)
		ps = &state;
	s = *src;
	e = s + nms;
	for(i = 0; dst == nil || i < len; i++){
		if(s >= e)
			break;
		k = mbrtowc(&wc, s, e - s, ps);
		if(k == (usize)-2)
			break;
		if(k == (usize)-1){
			if(dst != nil)
				*src = s;
			*__errno() = EILSEQ;
			return (usize)-1;
		}
		if(k == 0){
			if(dst != nil){
				dst[i] = 0;
				*src = nil;
			}
			return i;
		}
		if(dst != nil)
			dst[i] = wc;
		s += k;
	}
	if(dst != nil)
		*src = s;
	return i;
}

/* wcsrtombs converting at most nwc wide characters of src */
usize
wcsnrtombs(char *dst, int **src, usize nwc, usize len, Mbstate *ps)
{
	char b[UTFmax];
	int *p, *e;
	usize n, k;

	USED(ps);
	n = 0;
	e = *src + nwc;
	for(p = *src; p < e; p++){
		if(*p == 0){
			if(dst != nil){
				if(n >= len){
					*src = p;
					return n;
				}
				dst[n] = 0;
				*src = nil;
			}
			return n;
		}
		k = wcrtomb(b, *p, nil);
		if(k == (usize)-1){
			if(dst != nil)
				*src = p;
			*__errno() = EILSEQ;
			return k;
		}
		if(dst != nil){
			if(n+k > len){
				*src = p;
				return n;
			}
			memmove(dst+n, b, k);
		}
		n += k;
	}
	if(dst != nil)
		*src = p;
	return n;
}

uint
btowc(int c)
{
	if(c < 0 || c >= 0x80)
		return WEOF;
	return c;
}

int
wctob(uint c)
{
	if(c >= 0x80)
		return EOF;
	return c;
}

usize
wcslen(int *s)
{
	int *p;

	for(p = s; *p != 0; p++)
		;
	return p - s;
}

int*
wmemcpy(int *d, int *s, usize n)
{
	return memmove(d, s, n*sizeof(int));
}

int*
wmemmove(int *d, int *s, usize n)
{
	return memmove(d, s, n*sizeof(int));
}

int*
wmemset(int *d, int c, usize n)
{
	usize i;

	for(i = 0; i < n; i++)
		d[i] = c;
	return d;
}

int
wmemcmp(int *a, int *b, usize n)
{
	usize i;

	for(i = 0; i < n; i++)
		if(a[i] != b[i])
			return a[i] < b[i] ? -1 : 1;
	return 0;
}

int*
wmemchr(int *s, int c, usize n)
{
	usize i;

	for(i = 0; i < n; i++)
		if(s[i] == c)
			return s+i;
	return nil;
}
