/*
 * The ISO C stdlib.h functions that libc lacks.  libc has atof,
 * atoi, atol, atoll, strtod, strtol, strtoul, strtoll, strtoull,
 * abs, labs, rand, srand, qsort, getenv, atexit and abort.
 * wchar_t is a 32-bit int, as a Rune; multibyte is UTF-8.
 */
#include <u.h>
#include <libc.h>

typedef struct Div Div;
typedef struct Ldiv Ldiv;
typedef struct Lldiv Lldiv;

struct Div
{
	int	quot;
	int	rem;
};

struct Ldiv
{
	long	quot;
	long	rem;
};

struct Lldiv
{
	vlong	quot;
	vlong	rem;
};

enum
{
	EILSEQ	= 84,
	Nquick	= 32,
};

extern int	*__errno(void);

float
strtof(char *s, char **end)
{
	return strtod(s, end);
}

double
strtold(char *s, char **end)
{
	return strtod(s, end);
}

vlong
llabs(vlong n)
{
	return n < 0 ? -n : n;
}

Div
div(int a, int b)
{
	Div d;

	d.quot = a / b;
	d.rem = a % b;
	return d;
}

Ldiv
ldiv(long a, long b)
{
	Ldiv d;

	d.quot = a / b;
	d.rem = a % b;
	return d;
}

Lldiv
lldiv(vlong a, vlong b)
{
	Lldiv d;

	d.quot = a / b;
	d.rem = a % b;
	return d;
}

void*
bsearch(void *key, void *base, usize n, usize size, int (*cmp)(void*, void*))
{
	usize lo, hi, mid;
	char *p;
	int c;

	lo = 0;
	hi = n;
	while(lo < hi){
		mid = lo + (hi-lo)/2;
		p = (char*)base + mid*size;
		c = (*cmp)(key, p);
		if(c == 0)
			return p;
		if(c < 0)
			hi = mid;
		else
			lo = mid+1;
	}
	return nil;
}

extern void	__cxx_killkin(void);	/* proc.c */

void
_Exit(int status)
{
	char buf[16];

	__cxx_killkin();
	if(status == 0)
		_exits(nil);
	snprint(buf, sizeof buf, "%d", status);
	_exits(buf);
}

static void	(*quick[Nquick])(void);
static int	nquick;

int
at_quick_exit(void (*f)(void))
{
	if(nquick >= Nquick)
		return -1;
	quick[nquick++] = f;
	return 0;
}

void
quick_exit(int status)
{
	while(nquick > 0)
		(*quick[--nquick])();
	_Exit(status);
}

int
system(char *cmd)
{
	if(cmd == nil)
		return 0;	/* no command processor */
	return -1;
}

void*
aligned_alloc(usize align, usize size)
{
	return mallocalign(size, align, 0, 0);
}

/*
 * The multibyte functions: UTF-8, no shift state.
 */

/* the length of the character at s, or -1 if it is not one */
static int
mbchar(Rune *r, char *s, usize n)
{
	int k;

	if(n > UTFmax)
		n = UTFmax;
	if(!fullrune(s, n))
		return -1;
	k = chartorune(r, s);
	if(*r == Runeerror && k == 1)
		return -1;
	return k;
}

int
mbtowc(int *wc, char *s, usize n)
{
	Rune r;
	int k;

	if(s == nil)
		return 0;
	if(n == 0)
		return -1;
	if(*s == 0){
		if(wc != nil)
			*wc = 0;
		return 0;
	}
	k = mbchar(&r, s, n);
	if(k < 0){
		*__errno() = EILSEQ;
		return -1;
	}
	if(wc != nil)
		*wc = r;
	return k;
}

int
mblen(char *s, usize n)
{
	return mbtowc(nil, s, n);
}

int
wctomb(char *s, int wc)
{
	Rune r;

	if(s == nil)
		return 0;
	if(wc < 0 || wc > Runemax){
		*__errno() = EILSEQ;
		return -1;
	}
	r = wc;
	return runetochar(s, &r);
}

usize
mbstowcs(int *dst, char *src, usize n)
{
	Rune r;
	usize i;
	int k;

	for(i = 0; dst == nil || i < n; i++){
		if(*src == 0){
			if(dst != nil)
				dst[i] = 0;
			return i;
		}
		k = mbchar(&r, src, UTFmax);
		if(k < 0){
			*__errno() = EILSEQ;
			return (usize)-1;
		}
		if(dst != nil)
			dst[i] = r;
		src += k;
	}
	return i;
}

usize
wcstombs(char *dst, int *src, usize n)
{
	char b[UTFmax];
	Rune r;
	usize i;
	int k;

	for(i = 0; ; src++){
		if(*src < 0 || *src > Runemax){
			*__errno() = EILSEQ;
			return (usize)-1;
		}
		r = *src;
		k = runetochar(b, &r);
		if(*src == 0){
			if(dst != nil && i < n)
				dst[i] = 0;
			return i;
		}
		if(dst != nil){
			if(i+k > n)
				return i;
			memmove(dst+i, b, k);
		}
		i += k;
	}
}

/*
 * libc++'s random_device (_LIBCPP_USING_ARC4_RANDOM): 32 bits from
 * the kernel's /dev/random.
 */
u32int
arc4random(void)
{
	return truerand();
}

/* include/sys/random.h: at most 256 bytes at a time */
int
getentropy(void *buf, usize n)
{
	uchar *p, *e;
	ulong r;
	int i;

	if(n > 256){
		*__errno() = 5;	/* EIO */
		return -1;
	}
	p = buf;
	e = p + n;
	while(p < e){
		r = truerand();
		for(i = 0; i < 4 && p < e; i++, r >>= 8)
			*p++ = r;
	}
	return 0;
}
