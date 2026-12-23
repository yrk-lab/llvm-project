/*
 * ISO C stdio for include/stdio.h: a FILE is a file descriptor
 * with a buffer.  The formats are ISO C's, not print(2)'s, and are
 * done here, floating point with exact decimal digits.
 * Buffered output is flushed by an atexit function and by fflush;
 * stdout is line buffered, stderr unbuffered.
 */
#include <u.h>
#include <libc.h>

typedef struct FILE FILE;
typedef struct Out Out;
typedef struct In In;

enum
{
	EOF	= -1,
	Nfile	= 90,		/* FOPEN_MAX */
	Bufsize	= 8192,		/* BUFSIZ */
	Ltmpnam	= 64,		/* L_tmpnam */

	IOFBF	= 0,		/* _IOFBF */
	IOLBF	= 1,
	IONBF	= 2,

	/* FILE.flags */
	Fused	= 1<<0,
	Fread	= 1<<1,
	Fwrite	= 1<<2,
	Fappend	= 1<<3,
	Feof	= 1<<4,
	Ferr	= 1<<5,
	Fmybuf	= 1<<6,		/* buf is from malloc */

	/* FILE.state */
	Idle	= 0,
	Rd,
	Wr,
};

struct FILE
{
	int	fd;
	int	flags;
	int	mode;		/* IOFBF, IOLBF, IONBF */
	int	state;		/* Idle, Rd, Wr */
	uchar	*buf;
	long	size;
	uchar	*p;		/* next byte to read or write */
	uchar	*e;		/* end of the bytes read */
	int	nback;		/* bytes pushed back by ungetc: 0 or 1 */
	uchar	back;
	uchar	one;		/* the buffer when unbuffered */
};

static FILE files[Nfile] = {
	{0, Fused|Fread, IOFBF},
	{1, Fused|Fwrite, IOLBF},
	{2, Fused|Fwrite, IONBF},
};

FILE	*stdin = &files[0];
FILE	*stdout = &files[1];
FILE	*stderr = &files[2];

int	fflush(FILE*);
int	fputc(int, FILE*);
int	ungetc(int, FILE*);
usize	fwrite(void*, usize, usize, FILE*);

static int	atexitdone;

static void
flushall(void)
{
	fflush(nil);
}

static void
getbuf(FILE *f)
{
	if(f->buf != nil)
		return;
	if((f->flags&Fwrite) && !atexitdone){
		atexitdone = 1;
		atexit(flushall);
	}
	if(f->mode != IONBF){
		f->buf = malloc(Bufsize);
		if(f->buf != nil){
			f->size = Bufsize;
			f->flags |= Fmybuf;
			return;
		}
		f->mode = IONBF;
	}
	f->buf = &f->one;
	f->size = 1;
}

static int
flushw(FILE *f)
{
	long n;

	if(f->state != Wr)
		return 0;
	n = f->p - f->buf;
	f->p = f->buf;
	if(n <= 0)
		return 0;
	if(f->flags & Fappend)
		seek(f->fd, 0, 2);
	if(write(f->fd, f->buf, n) != n){
		f->flags |= Ferr;
		return EOF;
	}
	return 0;
}

/* drop the bytes read ahead, putting the file offset back */
static void
dropr(FILE *f)
{
	long n;

	n = (f->e - f->p) + f->nback;
	if(n > 0)
		seek(f->fd, -n, 1);
	f->p = f->e = f->buf;
	f->nback = 0;
}

static int
wsetup(FILE *f)
{
	if((f->flags & Fwrite) == 0){
		f->flags |= Ferr;
		return EOF;
	}
	if(f->state == Rd)
		dropr(f);
	if(f->state != Wr){
		getbuf(f);
		f->p = f->buf;
		f->state = Wr;
	}
	return 0;
}

static int
rsetup(FILE *f)
{
	if((f->flags & Fread) == 0){
		f->flags |= Ferr;
		return EOF;
	}
	if(f->state == Wr && flushw(f) != 0)
		return EOF;
	if(f->state != Rd){
		getbuf(f);
		f->p = f->e = f->buf;
		f->nback = 0;
		f->state = Rd;
	}
	return 0;
}

static int
fill(FILE *f)
{
	FILE *g;
	long n;

	if(f->flags & Feof)
		return EOF;
	/* a prompt on a line-buffered stream shows before reading */
	for(g = files; g < files+Nfile; g++)
		if((g->flags & Fused) && g->mode != IOFBF && g->state == Wr)
			flushw(g);
	n = read(f->fd, f->buf, f->size);
	if(n <= 0){
		f->flags |= n == 0 ? Feof : Ferr;
		return EOF;
	}
	f->p = f->buf;
	f->e = f->buf + n;
	return 0;
}

static FILE*
newfile(void)
{
	FILE *f;

	for(f = files; f < files+Nfile; f++)
		if((f->flags & Fused) == 0){
			memset(f, 0, sizeof *f);
			f->flags = Fused;
			return f;
		}
	return nil;
}

static int
openf(FILE *f, char *name, char *mode)
{
	int m, fd, plus, excl, flags;

	plus = strchr(mode, '+') != nil;
	excl = strchr(mode, 'x') != nil ? OEXCL : 0;
	m = plus ? ORDWR : mode[0] == 'r' ? OREAD : OWRITE;
	switch(mode[0]){
	case 'r':
		fd = open(name, m);
		flags = plus ? Fread|Fwrite : Fread;
		break;
	case 'w':
		fd = create(name, m|excl, 0666);
		flags = plus ? Fread|Fwrite : Fwrite;
		break;
	case 'a':
		fd = -1;
		if(!excl)
			fd = open(name, m);
		if(fd < 0)
			fd = create(name, m|excl, 0666);
		if(fd >= 0)
			seek(fd, 0, 2);
		flags = (plus ? Fread : 0)|Fwrite|Fappend;
		break;
	default:
		return -1;
	}
	if(fd < 0)
		return -1;
	memset(f, 0, sizeof *f);
	f->fd = fd;
	f->flags = Fused|flags;
	f->mode = IOFBF;
	return 0;
}

FILE*
fopen(char *name, char *mode)
{
	FILE *f;

	f = newfile();
	if(f == nil)
		return nil;
	if(openf(f, name, mode) < 0){
		f->flags = 0;
		return nil;
	}
	return f;
}

static int
closef(FILE *f)
{
	int r;

	r = 0;
	if(flushw(f) != 0)
		r = EOF;
	if(f->flags & Fmybuf)
		free(f->buf);
	if(close(f->fd) < 0)
		r = EOF;
	f->flags = 0;
	f->buf = nil;
	return r;
}

FILE*
freopen(char *name, char *mode, FILE *f)
{
	if(name == nil)
		return f;	/* the mode cannot change */
	closef(f);
	f->flags = Fused;
	if(openf(f, name, mode) < 0){
		f->flags = 0;
		return nil;
	}
	return f;
}

/* POSIX's: a FILE over an open file descriptor */
FILE*
fdopen(int fd, char *mode)
{
	FILE *f;
	int flags;

	switch(mode[0]){
	case 'r':
		flags = Fread;
		break;
	case 'w':
		flags = Fwrite;
		break;
	case 'a':
		flags = Fwrite|Fappend;
		seek(fd, 0, 2);
		break;
	default:
		return nil;
	}
	if(strchr(mode, '+') != nil)
		flags |= Fread|Fwrite;
	f = newfile();
	if(f == nil)
		return nil;
	f->fd = fd;
	f->flags = Fused|flags;
	f->mode = IOFBF;
	return f;
}

int
fileno(FILE *f)
{
	return f->fd;
}

int
fclose(FILE *f)
{
	if(f == nil || (f->flags & Fused) == 0)
		return EOF;
	return closef(f);
}

int
fflush(FILE *f)
{
	int r;

	if(f == nil){
		r = 0;
		for(f = files; f < files+Nfile; f++)
			if((f->flags & Fused) && flushw(f) != 0)
				r = EOF;
		return r;
	}
	if(f->state == Rd){
		dropr(f);
		f->state = Idle;
		return 0;
	}
	return flushw(f);
}

int
setvbuf(FILE *f, char *buf, int mode, usize size)
{
	if(mode != IOFBF && mode != IOLBF && mode != IONBF)
		return -1;
	fflush(f);
	if(f->flags & Fmybuf)
		free(f->buf);
	f->flags &= ~Fmybuf;
	f->buf = nil;
	f->size = 0;
	f->state = Idle;
	f->mode = mode;
	if(mode != IONBF && buf != nil && size > 0){
		f->buf = (uchar*)buf;
		f->size = size;
	}else if(mode != IONBF && size > 0){
		f->buf = malloc(size);
		if(f->buf != nil){
			f->size = size;
			f->flags |= Fmybuf;
		}
	}
	return 0;
}

void
setbuf(FILE *f, char *buf)
{
	setvbuf(f, buf, buf != nil ? IOFBF : IONBF, Bufsize);
}

int
fputc(int c, FILE *f)
{
	if(wsetup(f) != 0)
		return EOF;
	if(f->p >= f->buf + f->size && flushw(f) != 0)
		return EOF;
	*f->p++ = c;
	if(f->mode == IONBF || (f->mode == IOLBF && c == '\n'))
		if(flushw(f) != 0)
			return EOF;
	return c & 0xFF;
}

int
putc(int c, FILE *f)
{
	return fputc(c, f);
}

int
putchar(int c)
{
	return fputc(c, stdout);
}

usize
fwrite(void *a, usize size, usize n, FILE *f)
{
	uchar *p;
	usize total, left, k;
	long w;

	total = size*n;
	if(total == 0)
		return 0;
	if(wsetup(f) != 0)
		return 0;
	p = a;
	left = total;
	if(f->mode == IONBF || left >= f->size){
		if(flushw(f) != 0)
			return 0;
		if(f->flags & Fappend)
			seek(f->fd, 0, 2);
		while(left > 0){
			w = write(f->fd, p, left > 0x40000000 ? 0x40000000 : left);
			if(w <= 0){
				f->flags |= Ferr;
				return (total-left)/size;
			}
			p += w;
			left -= w;
		}
		return n;
	}
	while(left > 0){
		k = f->buf + f->size - f->p;
		if(k == 0){
			if(flushw(f) != 0)
				return (total-left)/size;
			continue;
		}
		if(k > left)
			k = left;
		memmove(f->p, p, k);
		f->p += k;
		p += k;
		left -= k;
	}
	if(f->mode == IOLBF && memchr(a, '\n', total) != nil)
		if(flushw(f) != 0)
			return 0;
	return n;
}

int
fputs(char *s, FILE *f)
{
	long n;

	n = strlen(s);
	if(fwrite(s, 1, n, f) != n)
		return EOF;
	return 0;
}

int
puts(char *s)
{
	if(fputs(s, stdout) == EOF || fputc('\n', stdout) == EOF)
		return EOF;
	return 0;
}

int
fgetc(FILE *f)
{
	if(rsetup(f) != 0)
		return EOF;
	if(f->nback){
		f->nback = 0;
		return f->back;
	}
	if(f->p >= f->e && fill(f) != 0)
		return EOF;
	return *f->p++;
}

int
getc(FILE *f)
{
	return fgetc(f);
}

int
getchar(void)
{
	return fgetc(stdin);
}

int
ungetc(int c, FILE *f)
{
	if(c == EOF || rsetup(f) != 0)
		return EOF;
	if(f->p > f->buf && f->nback == 0)
		*--f->p = c;
	else if(f->nback == 0){
		f->back = c;
		f->nback = 1;
	}else
		return EOF;
	f->flags &= ~Feof;
	return c & 0xFF;
}

usize
fread(void *a, usize size, usize n, FILE *f)
{
	uchar *p;
	usize total, left, k;
	long r;

	total = size*n;
	if(total == 0 || rsetup(f) != 0)
		return 0;
	p = a;
	left = total;
	if(f->nback){
		*p++ = f->back;
		f->nback = 0;
		left--;
	}
	while(left > 0){
		k = f->e - f->p;
		if(k > 0){
			if(k > left)
				k = left;
			memmove(p, f->p, k);
			f->p += k;
			p += k;
			left -= k;
			continue;
		}
		if(left >= f->size){
			/* large reads go straight to the caller */
			if(f->flags & Feof)
				break;
			r = read(f->fd, p, left > 0x40000000 ? 0x40000000 : left);
			if(r <= 0){
				f->flags |= r == 0 ? Feof : Ferr;
				break;
			}
			p += r;
			left -= r;
			continue;
		}
		if(fill(f) != 0)
			break;
	}
	return (total-left)/size;
}

char*
fgets(char *s, int n, FILE *f)
{
	char *p;
	int c;

	if(n <= 0)
		return nil;
	p = s;
	while(--n > 0){
		c = fgetc(f);
		if(c == EOF){
			if(p == s || (f->flags & Ferr))
				return nil;
			break;
		}
		*p++ = c;
		if(c == '\n')
			break;
	}
	*p = 0;
	return s;
}

static vlong
tell(FILE *f)
{
	vlong off;

	off = seek(f->fd, 0, 1);
	if(off < 0)
		return -1;
	if(f->state == Rd)
		off -= (f->e - f->p) + f->nback;
	else if(f->state == Wr)
		off += f->p - f->buf;
	return off;
}

static int
seekto(FILE *f, vlong off, int whence)
{
	if(f->state == Wr && flushw(f) != 0)
		return -1;
	if(f->state == Rd){
		if(whence == 1)
			off -= (f->e - f->p) + f->nback;
		f->p = f->e = f->buf;
		f->nback = 0;
	}
	f->state = Idle;
	if(seek(f->fd, off, whence) < 0)
		return -1;
	f->flags &= ~Feof;
	return 0;
}

int
fseek(FILE *f, long off, int whence)
{
	return seekto(f, off, whence);
}

long
ftell(FILE *f)
{
	return tell(f);
}

/* fseek and ftell with a 64-bit offset (POSIX off_t) */
int
fseeko(FILE *f, vlong off, int whence)
{
	return seekto(f, off, whence);
}

vlong
ftello(FILE *f)
{
	return tell(f);
}

void
rewind(FILE *f)
{
	seekto(f, 0, 0);
	f->flags &= ~Ferr;
}

int
fgetpos(FILE *f, vlong *pos)
{
	*pos = tell(f);
	return *pos < 0 ? -1 : 0;
}

int
fsetpos(FILE *f, vlong *pos)
{
	return seekto(f, *pos, 0);
}

int
feof(FILE *f)
{
	return (f->flags & Feof) != 0;
}

int
ferror(FILE *f)
{
	return (f->flags & Ferr) != 0;
}

void
clearerr(FILE *f)
{
	f->flags &= ~(Feof|Ferr);
}

/* remove(char*) and perror(char*) are libc's */

static char*
lastslash(char *s)
{
	char *p;

	p = strrchr(s, '/');
	return p;
}

/* copy old to new, then remove old: for a rename across directories */
static int
copyrm(char *old, char *new)
{
	char buf[8192];
	int in, out;
	long n;

	in = open(old, OREAD);
	if(in < 0)
		return -1;
	out = create(new, OWRITE, 0666);
	if(out < 0){
		close(in);
		return -1;
	}
	while((n = read(in, buf, sizeof buf)) > 0)
		if(write(out, buf, n) != n){
			n = -1;
			break;
		}
	close(in);
	close(out);
	if(n < 0){
		remove(new);
		return -1;
	}
	return remove(old);
}

int
rename(char *old, char *new)
{
	Dir d;
	char *so, *sn;
	long lo, ln;

	if(strcmp(old, new) == 0)
		return 0;
	so = lastslash(old);
	sn = lastslash(new);
	lo = so != nil ? so - old : -1;
	ln = sn != nil ? sn - new : -1;
	if(lo != ln || (lo > 0 && strncmp(old, new, lo) != 0))
		return copyrm(old, new);
	nulldir(&d);
	d.name = sn != nil ? sn+1 : new;
	if(dirwstat(old, &d) >= 0)
		return 0;
	/* the target exists: ISO replaces it */
	if(access(new, AEXIST) < 0 || remove(new) < 0)
		return -1;
	return dirwstat(old, &d) < 0 ? -1 : 0;
}

FILE*
tmpfile(void)
{
	static int n;
	char name[64];
	FILE *f;
	int i, fd;

	fd = -1;
	for(i = 0; i < 100 && fd < 0; i++){
		snprint(name, sizeof name, "/tmp/tf%d.%d", getpid(), n++);
		fd = create(name, ORDWR|ORCLOSE|OEXCL, 0600);
	}
	if(fd < 0)
		return nil;
	f = newfile();
	if(f == nil){
		close(fd);
		return nil;
	}
	f->fd = fd;
	f->flags = Fused|Fread|Fwrite;
	f->mode = IOFBF;
	return f;
}

char*
tmpnam(char *s)
{
	static char buf[Ltmpnam];
	static int n;
	int i;

	if(s == nil)
		s = buf;
	for(i = 0; i < 1000; i++){
		snprint(s, Ltmpnam, "/tmp/tn%d.%d", getpid(), n++);
		if(access(s, AEXIST) < 0)
			return s;
	}
	return nil;
}

/*
 * The printf family.  Out collects the output in a buffer: the
 * caller's for sprintf, a local one flushed to the FILE for
 * fprintf.
 */
struct Out
{
	char	*p;
	char	*e;		/* end of the room in the buffer */
	char	*buf;
	FILE	*f;		/* where a full buffer goes, or nil */
	long	n;		/* characters produced */
	int	err;
};

enum
{
	/* flags */
	Fminus	= 1<<0,
	Fplus	= 1<<1,
	Fspace	= 1<<2,
	Fsharp	= 1<<3,
	Fzero	= 1<<4,

	/* length modifiers */
	Lnone	= 0,
	Lhh,
	Lh,
	Ll,
	Lll,
	Lj,
	Lz,
	Lt,
	LL,

	Maxprec	= 400,
};

static void
oflush(Out *o)
{
	long n;

	n = o->p - o->buf;
	o->p = o->buf;
	if(n > 0 && fwrite(o->buf, 1, n, o->f) != n)
		o->err = 1;
}

static void
put(Out *o, char *s, long n)
{
	long k;

	if(n <= 0)
		return;
	o->n += n;
	while(n > 0){
		k = o->e - o->p;
		if(k == 0){
			if(o->f == nil)
				return;
			oflush(o);
			continue;
		}
		if(k > n)
			k = n;
		memmove(o->p, s, k);
		o->p += k;
		s += k;
		n -= k;
	}
}

static void
pad(Out *o, int c, long n)
{
	char b[32];

	memset(b, c, sizeof b);
	for(; n > 32; n -= 32)
		put(o, b, 32);
	put(o, b, n);
}

/* [spaces] prefix [zeros] body [spaces] */
static void
field(Out *o, int fl, int width, char *pre, int npre, long nzero, char *body, long nbody)
{
	long len;

	len = npre + nzero + nbody;
	if((fl & (Fminus|Fzero)) == 0)
		pad(o, ' ', width-len);
	put(o, pre, npre);
	if((fl & (Fminus|Fzero)) == Fzero)
		pad(o, '0', width-len);
	pad(o, '0', nzero);
	put(o, body, nbody);
	if(fl & Fminus)
		pad(o, ' ', width-len);
}

static void
fmtint(Out *o, int fl, int width, int prec, uvlong v, int neg, int conv)
{
	char buf[32], pre[4], *p, *dig;
	int base, nd, npre;
	long nzero;

	switch(conv){
	case 'o':
		base = 8;
		break;
	case 'x':
	case 'X':
	case 'p':
		base = 16;
		break;
	default:
		base = 10;
	}
	dig = conv == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
	p = buf + sizeof buf;
	while(v != 0){
		*--p = dig[v % base];
		v /= base;
	}
	nd = buf + sizeof buf - p;
	if(prec < 0)
		prec = 1;
	else
		fl &= ~Fzero;
	npre = 0;
	if(conv == 'd' || conv == 'i'){
		if(neg)
			pre[npre++] = '-';
		else if(fl & Fplus)
			pre[npre++] = '+';
		else if(fl & Fspace)
			pre[npre++] = ' ';
	}
	if(conv == 'p' || ((fl & Fsharp) && nd > 0 && (conv == 'x' || conv == 'X'))){
		pre[npre++] = '0';
		pre[npre++] = conv == 'X' ? 'X' : 'x';
	}
	if((fl & Fsharp) && conv == 'o' && prec <= nd)
		prec = nd+1;
	nzero = prec > nd ? prec-nd : 0;
	field(o, fl, width, pre, npre, nzero, p, nd);
}

/*
 * The exact decimal digits of x >= 0: those of the integer part,
 * then fraction digits until there are nfrac of them or nsig
 * significant digits in all.  *pt is the number of integer digits;
 * *sticky is set when nonzero digits are left out.
 */
static int
gendig(double x, char *d, int nfrac, int nsig, int *pt, int *sticky)
{
	FPdbleword w;
	uvlong m, ip, t, carry;
	u32int big[40], fr[40];
	int e2, nb, nl, i, k, s, nd, sig, nf, dg;
	char *p;

	w.x = x;
	e2 = (w.hi >> 20) & 0x7FF;
	m = (uvlong)(w.hi & 0xFFFFF) << 32 | w.lo;
	if(e2 == 0)
		e2 = 1;
	else
		m |= 1ULL << 52;
	e2 -= 1075;			/* x = m * 2^e2 */

	/* the integer part in base 1e9 */
	if(e2 >= 0)
		ip = m;
	else if(e2 > -64)
		ip = m >> -e2;
	else
		ip = 0;
	big[0] = ip % 1000000000;
	big[1] = ip / 1000000000 % 1000000000;
	big[2] = ip / 1000000000000000000ULL;
	nb = 3;
	for(s = e2; s > 0; s -= k){
		k = s > 28 ? 28 : s;
		carry = 0;
		for(i = 0; i < nb; i++){
			t = ((uvlong)big[i] << k) + carry;
			big[i] = t % 1000000000;
			carry = t / 1000000000;
		}
		while(carry != 0){
			big[nb++] = carry % 1000000000;
			carry /= 1000000000;
		}
	}
	while(nb > 0 && big[nb-1] == 0)
		nb--;
	nd = 0;
	for(i = nb-1; i >= 0; i--){
		/* 9 digits a word, less the leading zeros of the first */
		for(k = 100000000; k > 0; k /= 10)
			if(i < nb-1 || nd > 0 || big[i]/k != 0)
				d[nd++] = '0' + big[i]/k%10;
	}
	*pt = nd;
	sig = nd;

	/* the fraction, m mod 2^-e2, shifted so the point is at a word */
	*sticky = 0;
	if(e2 >= 0)
		return nd;
	k = -e2;
	if(k < 64)
		m &= (1ULL << k) - 1;
	s = (32 - k%32) % 32;
	nl = (k+s) / 32;
	memset(fr, 0, sizeof fr);
	fr[0] = m;
	fr[1] = m >> 32;
	if(s > 0){
		for(i = nl; i > 0; i--)
			fr[i] = fr[i]<<s | fr[i-1]>>(32-s);
		fr[0] <<= s;
	}
	p = d + nd;
	for(nf = 0; nf < nfrac && sig < nsig; nf++){
		for(i = 0; i < nl && fr[i] == 0; i++)
			;
		if(i == nl)
			break;
		carry = 0;
		for(i = 0; i <= nl; i++){
			t = (uvlong)fr[i]*10 + carry;
			fr[i] = t;
			carry = t >> 32;
		}
		dg = fr[nl];
		fr[nl] = 0;
		*p++ = '0' + dg;
		if(dg != 0 || sig > 0)
			sig++;
	}
	for(i = 0; i < nl; i++)
		if(fr[i] != 0)
			*sticky = 1;
	return p - d;
}

/* digits 0.d[0]d[1]... times 10^*pt, without leading zeros */
static char*
strip(char *d, int *nd, int *pt)
{
	while(*nd > 0 && *d == '0'){
		d++;
		(*nd)--;
		(*pt)--;
	}
	return d;
}

/* round to r digits, half to even on an exact tie; the new count */
static int
rnd(char *d, int nd, int r, int sticky, int *pt)
{
	int i, up;

	if(r >= nd)
		return nd;
	if(r < 0)
		return 0;
	up = d[r] > '5';
	if(d[r] == '5'){
		up = sticky;
		for(i = r+1; i < nd; i++)
			if(d[i] != '0')
				up = 1;
		if(!up && r > 0 && (d[r-1]-'0') % 2 == 1)
			up = 1;
	}
	if(!up)
		return r;
	for(i = r-1; i >= 0; i--){
		if(d[i] != '9'){
			d[i]++;
			return r;
		}
		d[i] = '0';
	}
	d[0] = '1';
	(*pt)++;
	return 1;
}

static int
dig(char *d, int nd, int k)
{
	if(k < 0 || k >= nd)
		return '0';
	return d[k];
}

enum
{
	Ndbuf	= 1200,		/* digits: 309 integer, 324+Maxprec fraction */
};

/* %e of x >= 0 into s; returns the length */
static int
fmte(char *s, double x, int prec, int sharp, int E)
{
	char buf[Ndbuf], *d, *p;
	int nd, pt, sticky, e, i, ae;

	nd = gendig(x, buf, Ndbuf-400, prec+2, &pt, &sticky);
	d = strip(buf, &nd, &pt);
	nd = rnd(d, nd, prec+1, sticky, &pt);
	e = nd > 0 ? pt-1 : 0;
	p = s;
	*p++ = dig(d, nd, 0);
	if(prec > 0 || sharp)
		*p++ = '.';
	for(i = 1; i <= prec; i++)
		*p++ = dig(d, nd, i);
	*p++ = E ? 'E' : 'e';
	*p++ = e < 0 ? '-' : '+';
	ae = e < 0 ? -e : e;
	if(ae >= 100)
		*p++ = '0' + ae/100;
	*p++ = '0' + ae/10%10;
	*p++ = '0' + ae%10;
	return p - s;
}

/* %f of x >= 0 into s */
static int
fmtf(char *s, double x, int prec, int sharp)
{
	char buf[Ndbuf], *d, *p;
	int nd, pt, sticky, i;

	nd = gendig(x, buf, prec+1, Ndbuf, &pt, &sticky);
	d = strip(buf, &nd, &pt);
	nd = rnd(d, nd, pt+prec, sticky, &pt);
	p = s;
	if(nd == 0 || pt <= 0)
		*p++ = '0';
	else
		for(i = 0; i < pt; i++)
			*p++ = dig(d, nd, i);
	if(prec > 0 || sharp)
		*p++ = '.';
	for(i = 0; i < prec; i++)
		*p++ = nd == 0 ? '0' : dig(d, nd, pt+i);
	return p - s;
}

/* %g of x >= 0 into s */
static int
fmtg(char *s, double x, int prec, int sharp, int E)
{
	char buf[Ndbuf], *d, *p, *q, *end;
	int nd, pt, sticky, e, n;

	if(prec == 0)
		prec = 1;
	nd = gendig(x, buf, Ndbuf-400, prec+1, &pt, &sticky);
	d = strip(buf, &nd, &pt);
	nd = rnd(d, nd, prec, sticky, &pt);
	e = nd > 0 ? pt-1 : 0;
	if(e < prec && e >= -4)
		n = fmtf(s, x, prec-1-e, sharp);
	else
		n = fmte(s, x, prec-1, sharp, E);
	if(sharp)
		return n;
	/* drop the trailing zeros of the fraction */
	end = s+n;
	for(q = s; q < end && *q != 'e' && *q != 'E'; q++)
		;
	if(memchr(s, '.', q-s) == nil)
		return n;
	p = q;
	while(p[-1] == '0')
		p--;
	if(p[-1] == '.')
		p--;
	memmove(p, q, end-q);
	return p + (end-q) - s;
}

/* %a of x >= 0 into s */
static int
fmta(char *s, double x, int prec, int sharp, int A)
{
	FPdbleword w;
	uvlong m, rem, half;
	int e, lead, nd, i, shift, ae;
	char *p, *hex, buf[8];

	hex = A ? "0123456789ABCDEF" : "0123456789abcdef";
	w.x = x;
	e = (w.hi >> 20) & 0x7FF;
	m = (uvlong)(w.hi & 0xFFFFF) << 32 | w.lo;
	if(e == 0 && m == 0)
		lead = 0;
	else if(e == 0){
		lead = 0;
		e = -1022;
	}else{
		lead = 1;
		e -= 1023;
	}
	nd = 13;
	if(prec >= 0 && prec < 13){
		shift = (13-prec)*4;
		half = 1ULL << (shift-1);
		rem = m & ((1ULL << shift) - 1);
		m >>= shift;
		if(rem > half || (rem == half && (m & 1)))
			m++;
		if(prec < 16 && (m >> prec*4) != 0){
			lead++;
			m &= (1ULL << prec*4) - 1;
		}
		nd = prec;
	}else if(prec < 0)
		for(; nd > 0 && (m & 0xF) == 0; nd--)
			m >>= 4;
	p = s;
	*p++ = '0' + lead;
	if(nd > 0 || prec > 0 || sharp)
		*p++ = '.';
	for(i = nd-1; i >= 0; i--)
		*p++ = hex[(m >> 4*i) & 0xF];
	for(i = nd; i < prec; i++)
		*p++ = '0';
	*p++ = A ? 'P' : 'p';
	*p++ = e < 0 ? '-' : '+';
	ae = e < 0 ? -e : e;
	i = 0;
	do{
		buf[i++] = '0' + ae%10;
		ae /= 10;
	}while(ae > 0);
	while(i > 0)
		*p++ = buf[--i];
	return p - s;
}

static void
fmtflt(Out *o, int fl, int width, int prec, double x, int conv)
{
	char buf[Maxprec+400], pre[4];
	FPdbleword w;
	int npre, n, up;
	char *body;

	up = conv == 'E' || conv == 'F' || conv == 'G' || conv == 'A';
	w.x = x;
	npre = 0;
	if(w.hi >> 31)
		pre[npre++] = '-';
	else if(fl & Fplus)
		pre[npre++] = '+';
	else if(fl & Fspace)
		pre[npre++] = ' ';
	body = buf;
	if(isNaN(x) || isInf(x, 0)){
		fl &= ~Fzero;
		if(isNaN(x))
			body = up ? "NAN" : "nan";
		else
			body = up ? "INF" : "inf";
		n = 3;
	}else{
		if(x < 0)
			x = -x;
		if(prec > Maxprec)
			prec = Maxprec;
		switch(conv){
		case 'a':
		case 'A':
			pre[npre++] = '0';
			pre[npre++] = up ? 'X' : 'x';
			n = fmta(buf, x, prec, fl & Fsharp, up);
			break;
		case 'e':
		case 'E':
			n = fmte(buf, x, prec < 0 ? 6 : prec, fl & Fsharp, up);
			break;
		case 'f':
		case 'F':
			n = fmtf(buf, x, prec < 0 ? 6 : prec, fl & Fsharp);
			break;
		default:
			n = fmtg(buf, x, prec < 0 ? 6 : prec, fl & Fsharp, up);
			break;
		}
	}
	field(o, fl, width, pre, npre, 0, body, n);
}

static void
fmtstr(Out *o, int fl, int width, int prec, char *s)
{
	long n;

	if(s == nil)
		s = "(null)";
	for(n = 0; (prec < 0 || n < prec) && s[n] != 0; n++)
		;
	field(o, fl, width, nil, 0, 0, s, n);
}

/* %ls: wide characters as UTF-8, prec counting bytes */
static void
fmtwstr(Out *o, int fl, int width, int prec, int *s)
{
	char b[UTFmax];
	Rune r;
	long n, k;
	int *p;

	if(s == nil){
		fmtstr(o, fl, width, prec, nil);
		return;
	}
	n = 0;
	for(p = s; *p != 0; p++){
		r = *p;
		k = runetochar(b, &r);
		if(prec >= 0 && n+k > prec)
			break;
		n += k;
	}
	if(!(fl & Fminus))
		pad(o, ' ', width-n);
	for(; s < p; s++){
		r = *s;
		put(o, b, runetochar(b, &r));
	}
	if(fl & Fminus)
		pad(o, ' ', width-n);
}

static int
doprint(Out *o, char *fmt, va_list ap)
{
	char *s, cb[UTFmax];
	int fl, width, prec, len, c;
	vlong sv;
	uvlong uv;
	Rune r;
	void *vp;

	while(*fmt != 0){
		for(s = fmt; *s != 0 && *s != '%'; s++)
			;
		put(o, fmt, s-fmt);
		if(*s == 0)
			break;
		fmt = s+1;

		fl = 0;
		for(;; fmt++){
			switch(*fmt){
			case '-': fl |= Fminus; continue;
			case '+': fl |= Fplus; continue;
			case ' ': fl |= Fspace; continue;
			case '#': fl |= Fsharp; continue;
			case '0': fl |= Fzero; continue;
			}
			break;
		}
		width = 0;
		if(*fmt == '*'){
			fmt++;
			width = va_arg(ap, int);
			if(width < 0){
				fl |= Fminus;
				width = -width;
			}
		}else
			while(*fmt >= '0' && *fmt <= '9')
				width = width*10 + *fmt++ - '0';
		prec = -1;
		if(*fmt == '.'){
			fmt++;
			prec = 0;
			if(*fmt == '*'){
				fmt++;
				prec = va_arg(ap, int);
				if(prec < 0)
					prec = -1;
			}else
				while(*fmt >= '0' && *fmt <= '9')
					prec = prec*10 + *fmt++ - '0';
		}
		if(fl & Fminus)
			fl &= ~Fzero;
		len = Lnone;
		switch(*fmt){
		case 'h':
			len = Lh;
			if(*++fmt == 'h'){
				len = Lhh;
				fmt++;
			}
			break;
		case 'l':
			len = Ll;
			if(*++fmt == 'l'){
				len = Lll;
				fmt++;
			}
			break;
		case 'q':
			len = Lll;
			fmt++;
			break;
		case 'j':
			len = Lj;
			fmt++;
			break;
		case 'z':
			len = Lz;
			fmt++;
			break;
		case 't':
			len = Lt;
			fmt++;
			break;
		case 'L':
			len = LL;
			fmt++;
			break;
		}
		c = *fmt;
		if(c == 0)
			break;
		fmt++;
		switch(c){
		case 'd':
		case 'i':
			switch(len){
			case Lhh: sv = (schar)va_arg(ap, int); break;
			case Lh: sv = (short)va_arg(ap, int); break;
			case Ll: sv = va_arg(ap, long); break;
			case Lll:
			case Lj:
			case LL: sv = va_arg(ap, vlong); break;
			case Lz:
			case Lt: sv = va_arg(ap, intptr); break;
			default: sv = va_arg(ap, int); break;
			}
			uv = sv < 0 ? -(uvlong)sv : sv;
			fmtint(o, fl, width, prec, uv, sv < 0, c);
			break;
		case 'u':
		case 'o':
		case 'x':
		case 'X':
			switch(len){
			case Lhh: uv = (uchar)va_arg(ap, int); break;
			case Lh: uv = (ushort)va_arg(ap, int); break;
			case Ll: uv = va_arg(ap, ulong); break;
			case Lll:
			case Lj:
			case LL: uv = va_arg(ap, uvlong); break;
			case Lz:
			case Lt: uv = va_arg(ap, uintptr); break;
			default: uv = va_arg(ap, uint); break;
			}
			fmtint(o, fl, width, prec, uv, 0, c);
			break;
		case 'p':
			vp = va_arg(ap, void*);
			fmtint(o, fl, width, prec, (uintptr)vp, 0, 'p');
			break;
		case 'c':
			if(len == Ll){
				r = va_arg(ap, uint);
				field(o, fl, width, nil, 0, 0, cb, runetochar(cb, &r));
			}else{
				cb[0] = va_arg(ap, int);
				field(o, fl, width, nil, 0, 0, cb, 1);
			}
			break;
		case 's':
			if(len == Ll)
				fmtwstr(o, fl, width, prec, va_arg(ap, int*));
			else
				fmtstr(o, fl, width, prec, va_arg(ap, char*));
			break;
		case 'e':
		case 'E':
		case 'f':
		case 'F':
		case 'g':
		case 'G':
		case 'a':
		case 'A':
			fmtflt(o, fl, width, prec, va_arg(ap, double), c);
			break;
		case 'n':
			vp = va_arg(ap, void*);
			switch(len){
			case Lhh: *(schar*)vp = o->n; break;
			case Lh: *(short*)vp = o->n; break;
			case Ll: *(long*)vp = o->n; break;
			case Lll:
			case Lj: *(vlong*)vp = o->n; break;
			case Lz:
			case Lt: *(intptr*)vp = o->n; break;
			default: *(int*)vp = o->n; break;
			}
			break;
		case '%':
			put(o, "%", 1);
			break;
		default:
			cb[0] = c;
			put(o, "%", 1);
			put(o, cb, 1);
			break;
		}
	}
	return o->n;
}

int
vfprintf(FILE *f, char *fmt, va_list ap)
{
	char buf[512];
	Out o;

	o.buf = o.p = buf;
	o.e = buf + sizeof buf;
	o.f = f;
	o.n = 0;
	o.err = 0;
	doprint(&o, fmt, ap);
	oflush(&o);
	if(o.err || ferror(f))
		return -1;
	return o.n;
}

int
vprintf(char *fmt, va_list ap)
{
	return vfprintf(stdout, fmt, ap);
}

int
fprintf(FILE *f, char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vfprintf(f, fmt, ap);
	va_end(ap);
	return n;
}

int
printf(char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vfprintf(stdout, fmt, ap);
	va_end(ap);
	return n;
}

int
vsnprintf(char *s, usize size, char *fmt, va_list ap)
{
	char dummy[1];
	Out o;

	if(size == 0){
		s = dummy;
		size = 1;
	}
	o.buf = o.p = s;
	o.e = s + size-1;
	o.f = nil;
	o.n = 0;
	o.err = 0;
	doprint(&o, fmt, ap);
	*o.p = 0;
	return o.n;
}

int
vsprintf(char *s, char *fmt, va_list ap)
{
	return vsnprintf(s, 0x7FFFFFFF, fmt, ap);
}

/* the formatted string in memory from malloc (GNU, BSD) */
int
vasprintf(char **sp, char *fmt, va_list ap)
{
	va_list aq;
	char *s;
	int n;

	aq = ap;	/* a va_list is a pointer here */
	n = vsnprintf(nil, 0, fmt, aq);
	if(n < 0)
		return -1;
	s = malloc(n+1);
	if(s == nil)
		return -1;
	vsnprintf(s, n+1, fmt, ap);
	*sp = s;
	return n;
}

int
snprintf(char *s, usize size, char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(s, size, fmt, ap);
	va_end(ap);
	return n;
}

int
sprintf(char *s, char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(s, 0x7FFFFFFF, fmt, ap);
	va_end(ap);
	return n;
}

/*
 * The scanf family: d i u o x X p s c [ n % and e f g a, with
 * the length modifiers; one character of push-back.
 */
struct In
{
	FILE	*f;
	char	*s;
	long	n;		/* characters consumed */
};

static int
inget(In *in)
{
	int c;

	if(in->f != nil)
		c = fgetc(in->f);
	else if(*in->s == 0)
		c = EOF;
	else
		c = *(uchar*)in->s++;
	if(c != EOF)
		in->n++;
	return c;
}

static void
inunget(In *in, int c)
{
	if(c == EOF)
		return;
	in->n--;
	if(in->f != nil)
		ungetc(c, in->f);
	else
		in->s--;
}

static int
isspc(int c)
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

static int
digval(int c)
{
	if(c >= '0' && c <= '9')
		return c - '0';
	if(c >= 'a' && c <= 'z')
		return c - 'a' + 10;
	if(c >= 'A' && c <= 'Z')
		return c - 'A' + 10;
	return 99;
}

/* skip white space; returns EOF at the end of input */
static int
skipsp(In *in)
{
	int c;

	do
		c = inget(in);
	while(isspc(c));
	inunget(in, c);
	return c == EOF ? EOF : 0;
}

/* the characters of a number, at most w of them */
static int
scanint(In *in, char *buf, int w, int base)
{
	char *p;
	int c;

	p = buf;
	c = inget(in);
	if((c == '-' || c == '+') && w > 1){
		*p++ = c;
		w--;
		c = inget(in);
	}
	if(c == '0' && (base == 0 || base == 16) && w > 1){
		*p++ = c;
		w--;
		c = inget(in);
		if((c == 'x' || c == 'X') && w > 1){
			*p++ = c;
			w--;
			c = inget(in);
			base = 16;
		}else if(base == 0)
			base = 8;
	}
	if(base == 0)
		base = 10;
	while(w > 0 && c != EOF && digval(c) < base){
		*p++ = c;
		w--;
		c = inget(in);
	}
	inunget(in, c);
	*p = 0;
	return p - buf;
}

static int
scanflt(In *in, char *buf, int w)
{
	char *p;
	int c, nd;

	p = buf;
	nd = 0;
	c = inget(in);
	if((c == '-' || c == '+') && w > 1){
		*p++ = c;
		w--;
		c = inget(in);
	}
	while(w > 0 && c >= '0' && c <= '9'){
		*p++ = c;
		w--;
		nd++;
		c = inget(in);
	}
	if(w > 0 && c == '.'){
		*p++ = c;
		w--;
		c = inget(in);
		while(w > 0 && c >= '0' && c <= '9'){
			*p++ = c;
			w--;
			nd++;
			c = inget(in);
		}
	}
	if(nd > 0 && w > 1 && (c == 'e' || c == 'E')){
		*p++ = c;
		w--;
		c = inget(in);
		if((c == '-' || c == '+') && w > 1){
			*p++ = c;
			w--;
			c = inget(in);
		}
		while(w > 0 && c >= '0' && c <= '9'){
			*p++ = c;
			w--;
			c = inget(in);
		}
	}
	inunget(in, c);
	*p = 0;
	return nd;
}

static void
storeint(void *vp, int len, uvlong v)
{
	switch(len){
	case Lhh: *(schar*)vp = v; break;
	case Lh: *(short*)vp = v; break;
	case Ll: *(long*)vp = v; break;
	case Lll:
	case Lj:
	case LL: *(vlong*)vp = v; break;
	case Lz:
	case Lt: *(intptr*)vp = v; break;
	default: *(int*)vp = v; break;
	}
}

static int
doscan(In *in, char *fmt, va_list ap)
{
	char buf[512], set[256], *s;
	int nconv, c, w, len, skip, conv, base, neg, n;
	uvlong v;
	double d;

	nconv = 0;
	c = 0;
	for(; *fmt != 0; fmt++){
		if(isspc(*fmt)){
			skipsp(in);
			continue;
		}
		if(*fmt != '%' || fmt[1] == '%'){
			if(*fmt == '%'){
				fmt++;
				if(skipsp(in) == EOF)
					goto inputfail;
			}
			c = inget(in);
			if(c == EOF)
				goto inputfail;
			if(c != *(uchar*)fmt){
				inunget(in, c);
				return nconv;
			}
			continue;
		}
		fmt++;
		skip = 0;
		if(*fmt == '*'){
			skip = 1;
			fmt++;
		}
		w = 0;
		while(*fmt >= '0' && *fmt <= '9')
			w = w*10 + *fmt++ - '0';
		len = Lnone;
		switch(*fmt){
		case 'h':
			len = Lh;
			if(*++fmt == 'h'){
				len = Lhh;
				fmt++;
			}
			break;
		case 'l':
			len = Ll;
			if(*++fmt == 'l'){
				len = Lll;
				fmt++;
			}
			break;
		case 'j': len = Lj; fmt++; break;
		case 'z': len = Lz; fmt++; break;
		case 't': len = Lt; fmt++; break;
		case 'L': len = LL; fmt++; break;
		}
		conv = *fmt;
		if(conv == 0)
			break;
		if(conv != '[' && conv != 'c' && conv != 'n')
			if(skipsp(in) == EOF)
				goto inputfail;
		switch(conv){
		case 'n':
			if(!skip)
				storeint(va_arg(ap, void*), len, in->n);
			continue;
		case 'd':
		case 'i':
		case 'u':
		case 'o':
		case 'x':
		case 'X':
		case 'p':
			base = conv == 'd' || conv == 'u' ? 10 : conv == 'i' ? 0 : conv == 'o' ? 8 : 16;
			if(w <= 0 || w >= sizeof buf)
				w = sizeof buf - 1;
			n = scanint(in, buf, w, base);
			s = buf;
			neg = 0;
			if(*s == '-' || *s == '+')
				neg = *s++ == '-';
			if(n == 0 || *s == 0)
				goto matchfail;
			v = strtoull(s, nil, base);
			if(neg)
				v = -v;
			if(skip)
				continue;
			if(conv == 'p')
				*va_arg(ap, void**) = (void*)(uintptr)v;
			else
				storeint(va_arg(ap, void*), len, v);
			break;
		case 'e':
		case 'E':
		case 'f':
		case 'F':
		case 'g':
		case 'G':
		case 'a':
		case 'A':
			if(w <= 0 || w >= sizeof buf)
				w = sizeof buf - 1;
			if(scanflt(in, buf, w) == 0)
				goto matchfail;
			d = strtod(buf, nil);
			if(skip)
				continue;
			if(len == Ll || len == LL)
				*va_arg(ap, double*) = d;
			else
				*va_arg(ap, float*) = d;
			break;
		case 's':
		case 'c':
		case '[':
			if(conv == '['){
				fmt++;
				neg = 0;
				if(*fmt == '^'){
					neg = 1;
					fmt++;
				}
				memset(set, neg, sizeof set);
				if(*fmt == ']')
					set[*(uchar*)fmt++] = !neg;
				for(; *fmt != 0 && *fmt != ']'; fmt++){
					if(fmt[1] == '-' && fmt[2] != ']' && fmt[2] != 0){
						for(c = *(uchar*)fmt; c <= *(uchar*)(fmt+2); c++)
							set[c] = !neg;
						fmt += 2;
					}else
						set[*(uchar*)fmt] = !neg;
				}
				if(*fmt == 0)
					return nconv;
			}
			if(w <= 0)
				w = conv == 'c' ? 1 : 0x7FFFFFFF;
			s = skip ? nil : va_arg(ap, char*);
			n = 0;
			for(; n < w; n++){
				c = inget(in);
				if(c == EOF)
					break;
				if((conv == 's' && isspc(c)) || (conv == '[' && !set[c])){
					inunget(in, c);
					break;
				}
				if(s != nil)
					*s++ = c;
			}
			if(n == 0){
				if(c == EOF)
					goto inputfail;
				goto matchfail;
			}
			if(conv == 'c' && n < w)
				goto matchfail;
			if(s != nil && conv != 'c')
				*s = 0;
			if(skip)
				continue;
			break;
		default:
			return nconv;
		}
		nconv++;
	}
	return nconv;

inputfail:
	return nconv == 0 ? EOF : nconv;
matchfail:
	return nconv;
}

int
vfscanf(FILE *f, char *fmt, va_list ap)
{
	In in;

	in.f = f;
	in.s = nil;
	in.n = 0;
	return doscan(&in, fmt, ap);
}

int
vscanf(char *fmt, va_list ap)
{
	return vfscanf(stdin, fmt, ap);
}

int
vsscanf(char *s, char *fmt, va_list ap)
{
	In in;

	in.f = nil;
	in.s = s;
	in.n = 0;
	return doscan(&in, fmt, ap);
}

int
fscanf(FILE *f, char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vfscanf(f, fmt, ap);
	va_end(ap);
	return n;
}

int
scanf(char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vfscanf(stdin, fmt, ap);
	va_end(ap);
	return n;
}

int
sscanf(char *s, char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsscanf(s, fmt, ap);
	va_end(ap);
	return n;
}
