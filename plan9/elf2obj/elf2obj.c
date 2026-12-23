/*
 * elf2obj: turn a relocatable ELF object from clang
 * (--target=x86_64-unknown-plan9-kencc) into a Plan 9 object file
 * that 6l links: a .6.
 *
 * Usage: elf2obj [-n name] in.o out.6
 *	-n	the source file's name, for the line history
 *
 * 6l copies BYTE, WORD, LONG and QUAD in a TEXT to the program as they
 * are, and LONG and QUAD take a symbol's address.  So code needs no
 * translation: calls become CALL, 5 bytes in 6l as in the ELF, 32-bit
 * absolute addresses become LONG $sym+off(SB), and the rest is raw.
 *
 * Each section (clang is run with -ffunction-sections and
 * -fdata-sections) becomes one TEXT or one GLOBL with its DATA, named
 * after the symbol at its start, or a static name made up here.  What
 * 6l has no way to say is an error.
 *
 * Line numbers come from .debug_line (DWARF 4).  The locals' names and
 * places do not make it.
 *
 * Plain C over stdio, as elf2aout.
 */
#define _POSIX_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef unsigned char uchar;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef long long s64;

enum {
	ET_REL = 1,
	EM_X86_64 = 62,

	SHT_SYMTAB = 2,
	SHT_RELA = 4,
	SHT_NOBITS = 8,
	SHT_INIT_ARRAY = 14,
	SHT_FINI_ARRAY = 15,
	SHT_LLVM_DEPENDENT_LIBRARIES = 0x6fff4c04,
	SHF_ALLOC = 2,
	SHF_EXECINSTR = 4,
	SHF_TLS = 0x400,

	SHN_UNDEF = 0,
	SHN_LORESERVE = 0xff00,
	SHN_ABS = 0xfff1,
	SHN_COMMON = 0xfff2,

	STB_LOCAL = 0,
	STB_WEAK = 2,
	STT_SECTION = 3,
	STT_FILE = 4,
	STT_GNU_IFUNC = 10,

	R_X86_64_64 = 1,
	R_X86_64_PC32 = 2,
	R_X86_64_PLT32 = 4,
	R_X86_64_32 = 10,
	R_X86_64_32S = 11,

	/* from 6.out.h: the format, so these do not change */
	NSYM = 50,
	NOPROF = 1,
	DUPOK = 2,

	ABYTE = 30,
	ACALL = 31,
	ADATA = 45,
	AGLOBL = 54,
	AHISTORY = 56,
	ALONG = 107,
	ANAME = 132,
	ARET = 169,
	ATEXT = 226,
	AEND = 335,
	AQUAD = 445,

	D_NONE = 111,
	D_EXTERN = 113,
	D_STATIC = 114,
	D_CONST = 117,
	D_SCONST = 119,
	D_ADDR = 120,
	D_FILE = 121,

	T_TYPE = 1<<0,
	T_INDEX = 1<<1,
	T_OFFSET = 1<<2,
	T_SYM = 1<<4,
	T_SCONST = 1<<5,
	T_64 = 1<<6
};

typedef struct Name Name;
typedef struct Sect Sect;
typedef struct Sym Sym;
typedef struct Rel Rel;
typedef struct Line Line;
typedef struct File File;
typedef struct Addr Addr;

struct Name {
	char	*name;
	int	type;		/* D_EXTERN or D_STATIC */
	int	idx;		/* where it is in h[], if it still is */
};

struct Sect {
	char	*name;
	u32	type;
	u64	flags;
	u64	off;
	u64	size;
	u32	link;
	u32	info;
	u64	align;
	Name	*sym;		/* what it is called in the .6 */
	int	weak;
	Rel	*rel;
	int	nrel;
	Line	*line;		/* by offset */
	int	nline;
};

struct Line {
	u64	off;
	int	file;		/* 0 if there is none */
	u32	line;
};

struct File {
	char	*name;
	u32	max;		/* last line used */
	u32	base;		/* where it starts in the .6's numbering */
};

struct Sym {
	char	*name;
	int	bind;
	int	type;
	u32	shndx;
	u64	value;
	u64	size;
	Name	*sym;		/* undefined and common ones */
};

struct Rel {
	u64	off;
	u32	type;
	u32	sym;
	s64	add;
};

struct Addr {
	int	type;
	int	index;
	int	scale;
	s64	offset;
	Name	*sym;
	uchar	*scon;
};

static char	*infile;
static uchar	*elf;
static u64	elflen;
static FILE	*out;
static Sect	*sects;
static int	nsect;
static Sym	*syms;
static int	nsym;
static Name	*h[NSYM];
static int	hnext = 1;
static u32	line = 1;
static File	*files;		/* from 1 */
static int	nfile;
static int	errors;

static void
fatal(char *msg)
{
	fprintf(stderr, "elf2obj: %s: %s\n", infile, msg);
	exit(1);
}

static void
error(char *where, char *msg)
{
	fprintf(stderr, "elf2obj: %s: %s: %s\n", infile, where, msg);
	errors++;
}

static void*
emalloc(size_t n)
{
	void *p;

	p = calloc(1, n ? n : 1);
	if(p == NULL)
		fatal("out of memory");
	return p;
}

static u64
get(u64 off, int n)
{
	u64 v;
	int i;

	if(off > elflen || (u64)n > elflen-off)
		fatal("truncated ELF");
	v = 0;
	for(i = n-1; i >= 0; i--)
		v = v<<8 | elf[off+i];
	return v;
}

static char*
str(int strtab, u64 off)
{
	Sect *s;

	if(strtab <= 0 || strtab >= nsect)
		fatal("bad string table");
	s = &sects[strtab];
	if(off >= s->size || memchr(elf+s->off+off, 0, s->size-off) == NULL)
		fatal("bad string");
	return (char*)elf+s->off+off;
}

static void
put(u64 v, int n)
{
	while(n-- > 0){
		fputc(v & 0xff, out);
		v >>= 8;
	}
}

/* the symbol's number in the .6, with an ANAME if it has none now */
static int
symnum(Name *s, int keep)
{
	if(s == NULL)
		return 0;
	if(s->idx != 0 && h[s->idx] == s)
		return s->idx;
	if(hnext == keep && ++hnext >= NSYM)
		hnext = 1;
	s->idx = hnext;
	h[hnext] = s;
	if(++hnext >= NSYM)
		hnext = 1;
	put(ANAME, 2);
	put(s->type, 1);
	put(s->idx, 1);
	fwrite(s->name, 1, strlen(s->name)+1, out);
	return s->idx;
}

static void
putaddr(Addr *a, int sym)
{
	int t;

	t = 0;
	if(a->index != D_NONE || a->scale != 0)
		t |= T_INDEX;
	if(sym != 0)
		t |= T_SYM;
	if(a->type == D_SCONST)
		t |= T_SCONST;
	else{
		if(a->type != D_NONE)
			t |= T_TYPE;
		if(a->offset != 0){
			t |= T_OFFSET;
			if((s64)(int)a->offset != a->offset)
				t |= T_64;
		}
	}
	put(t, 1);
	if(t & T_INDEX){
		put(a->index, 1);
		put(a->scale, 1);
	}
	if(t & T_OFFSET)
		put(a->offset, t & T_64 ? 8 : 4);
	if(t & T_SYM)
		put(sym, 1);
	if(t & T_SCONST)
		fwrite(a->scon, 1, 8, out);
	if(t & T_TYPE)
		put(a->type, 1);
}

static Addr
none(void)
{
	Addr a;

	memset(&a, 0, sizeof a);
	a.type = D_NONE;
	a.index = D_NONE;
	return a;
}

static Addr
con(s64 v)
{
	Addr a;

	a = none();
	a.type = D_CONST;
	a.offset = v;
	return a;
}

static Addr
mem(Name *s, s64 off, int scale)
{
	Addr a;

	a = none();
	a.type = s->type;
	a.sym = s;
	a.offset = off;
	a.scale = scale;
	return a;
}

/* $sym+off(SB) */
static Addr
addrof(Name *s, s64 off)
{
	Addr a;

	a = none();
	a.type = D_ADDR;
	a.index = s->type;
	a.sym = s;
	a.offset = off;
	return a;
}

static void
prog(int as, Addr from, Addr to)
{
	int f, t;

	f = symnum(from.sym, 0);
	t = symnum(to.sym, f);
	put(as, 2);
	put(line, 4);
	putaddr(&from, f);
	putaddr(&to, t);
}

static Name*
mkname(char *name, int type)
{
	Name *n;

	n = emalloc(sizeof *n);
	n->name = name;
	n->type = type;
	return n;
}

static void
readelf(void)
{
	u64 shoff, p;
	int i, j, shstr, symtab;
	Sect *s, *t;
	Sym *y;
	Rel *r;

	if(elflen < 64 || memcmp(elf, "\177ELF\2\1", 6) != 0
	|| get(16, 2) != ET_REL || get(18, 2) != EM_X86_64)
		fatal("not an amd64 ELF object");
	shoff = get(40, 8);
	nsect = get(60, 2);
	shstr = get(62, 2);
	if(nsect == 0 && shoff != 0){	/* too many for the header */
		nsect = get(shoff+32, 8);
		if(shstr == 0xffff)
			shstr = get(shoff+40, 4);
	}
	sects = emalloc(nsect * sizeof *sects);
	for(i = 0; i < nsect; i++){
		s = &sects[i];
		p = shoff + (u64)i*64;
		s->type = get(p+4, 4);
		s->flags = get(p+8, 8);
		s->off = get(p+24, 8);
		s->size = get(p+32, 8);
		s->link = get(p+40, 4);
		s->info = get(p+44, 4);
		s->align = get(p+48, 8);
		if(i > 0 && s->type != SHT_NOBITS
		&& (s->off > elflen || s->size > elflen-s->off))
			fatal("truncated ELF");
	}
	symtab = 0;
	for(i = 1; i < nsect; i++){
		sects[i].name = str(shstr, get(shoff+(u64)i*64, 4));
		if(sects[i].type == SHT_SYMTAB)
			symtab = i;
	}
	if(symtab == 0)
		return;
	s = &sects[symtab];
	nsym = s->size/24;
	syms = emalloc(nsym * sizeof *syms);
	for(i = 1; i < nsym; i++){
		y = &syms[i];
		p = s->off + (u64)i*24;
		y->name = str(s->link, get(p, 4));
		y->bind = get(p+4, 1)>>4;
		y->type = get(p+4, 1)&0xf;
		y->shndx = get(p+6, 2);
		y->value = get(p+8, 8);
		y->size = get(p+16, 8);
		if(y->shndx == 0xffff)
			fatal("too many sections");
	}
	for(i = 1; i < nsect; i++){
		s = &sects[i];
		if(s->type != SHT_RELA || s->info == 0 || s->info >= (u32)nsect)
			continue;
		t = &sects[s->info];
		t->nrel = s->size/24;
		t->rel = emalloc(t->nrel * sizeof *t->rel);
		for(j = 0; j < t->nrel; j++){
			r = &t->rel[j];
			p = s->off + (u64)j*24;
			r->off = get(p, 8);
			r->type = get(p+8, 4);
			r->sym = get(p+12, 4);
			r->add = get(p+16, 8);
			if(r->sym >= (u32)nsym)
				fatal("bad relocation");
		}
	}
}

/* sections that go into the .6 */
static int
wanted(Sect *s)
{
	/* an empty .text.name is a function that can't be reached */
	return (s->flags & SHF_ALLOC) != 0
		&& (s->size != 0 || strncmp(s->name, ".text.", 6) == 0)
		&& strcmp(s->name, ".eh_frame") != 0
		&& strncmp(s->name, ".note", 5) != 0;
}

/*
 * Each object's table of constructors is global data under a name of its
 * own, _init_array_priority_hash_section, for c++l to collect: 6l doesn't
 * know them.
 */
static char*
initname(Sect *s, int i)
{
	static u64 sum;
	u64 o;
	char *n;

	if(sum == 0){
		sum = 14695981039346656037ULL;	/* FNV-1a */
		for(o = 0; o < elflen; o++)
			sum = (sum ^ elf[o])*1099511628211ULL;
	}
	n = emalloc(64);
	sprintf(n, "_init_array_%05d_%016llx_%d",
		s->name[11] == '.' ? atoi(s->name+12) : 65535,
		(unsigned long long)sum, i);
	return n;
}

/* name the sections after the symbols they hold, and check both */
static void
names(void)
{
	int i;
	Sym *y;
	Sect *s;
	char *n;

	for(i = 1; i < nsym; i++){
		y = &syms[i];
		if(y->type == STT_SECTION || y->type == STT_FILE)
			continue;
		if(y->type == STT_GNU_IFUNC)
			error(y->name, "ifunc symbols are not supported");
		if(y->shndx == SHN_UNDEF || y->shndx == SHN_COMMON){
			y->sym = mkname(y->name,
				y->bind == STB_LOCAL ? D_STATIC : D_EXTERN);
			continue;
		}
		if(y->shndx >= SHN_LORESERVE || y->shndx >= (u32)nsect){
			error(y->name, "absolute symbols are not supported");
			continue;
		}
		s = &sects[y->shndx];
		if(y->value == 0 && s->sym == NULL){
			s->sym = mkname(y->name,
				y->bind == STB_LOCAL ? D_STATIC : D_EXTERN);
			s->weak = y->bind == STB_WEAK;
		}else if(y->bind != STB_LOCAL){
			if(y->value == 0 && s->sym->type == D_STATIC){
				/* the global name wins; uses go by section */
				s->sym = mkname(y->name, D_EXTERN);
				s->weak = y->bind == STB_WEAK;
			}else
				error(y->name, "a second name, or one inside "
					"a function or variable");
		}
	}
	for(i = 1; i < nsect; i++){
		s = &sects[i];
		if(!wanted(s))
			continue;
		if(s->flags & SHF_TLS)
			error(s->name, "thread-local data is not supported");
		if(s->type == SHT_FINI_ARRAY)
			error(s->name, "destructor functions are not supported");
		if(s->type == SHT_INIT_ARRAY)
			s->sym = mkname(initname(s, i), D_EXTERN);
		if((s->flags & SHF_EXECINSTR) == 0 && s->align > 8)
			error(s->sym ? s->sym->name : s->name,
				"6l aligns data to 8 bytes at most");
		if(s->sym == NULL){
			n = emalloc(32);
			sprintf(n, ".data%d", i);
			s->sym = mkname(n, D_STATIC);
		}
	}
}

/* what a relocation points at: a name and an offset from it */
static Name*
target(Rel *r, s64 *off, char *where)
{
	Sym *y;

	y = &syms[r->sym];
	*off = r->add;
	if(y->sym != NULL)
		return y->sym;
	if(y->shndx == 0 || y->shndx >= (u32)nsect
	|| sects[y->shndx].sym == NULL){
		error(where, "relocation against nothing");
		return NULL;
	}
	*off += y->value;
	return sects[y->shndx].sym;
}

static int
relcmp(const void *a, const void *b)
{
	const Rel *x, *y;

	x = a;
	y = b;
	return x->off < y->off ? -1 : x->off > y->off;
}

/* the line number at pc, and where the next one starts */
static u64
setline(Sect *s, u64 pc)
{
	int i;
	u64 next;

	next = s->size;
	for(i = 0; i < s->nline; i++){
		if(s->line[i].off > pc){
			next = s->line[i].off;
			break;
		}
		if(s->line[i].file != 0 && s->line[i].line != 0)
			line = files[s->line[i].file].base + s->line[i].line - 1;
	}
	return next;
}

static void
bytes(uchar *p, u64 n)
{
	int w;

	while(n > 0){
		w = n >= 8 ? 8 : n >= 4 ? 4 : 1;
		prog(w == 8 ? AQUAD : w == 4 ? ALONG : ABYTE,
			con(w == 8 ? (s64)get(p-elf, 8) :
				w == 4 ? (s64)(int)get(p-elf, 4) : *p), none());
		p += w;
		n -= w;
	}
}

/* code of s from pc to end */
static void
raw(Sect *s, u64 pc, u64 end)
{
	u64 next;

	while(pc < end){
		next = setline(s, pc);
		if(next > end)
			next = end;
		bytes(elf+s->off+pc, next-pc);
		pc = next;
	}
}

/* if p is SUBQ $n, SP (op 0xec) or ADDQ $n, SP (0xc4): n and its length */
static int
adjsp(uchar *p, u64 n, int op, u64 *v)
{
	if(n >= 4 && p[0] == 0x48 && p[1] == 0x83 && p[2] == op && p[3] < 0x80){
		*v = p[3];
		return 4;
	}
	if(n >= 7 && p[0] == 0x48 && p[1] == 0x81 && p[2] == op){
		*v = get(p+3-elf, 4);
		if(*v >= 0x80 && *v < 0x80000000)
			return 7;
	}
	return 0;
}

static void
text(Sect *s)
{
	uchar *p;
	u64 pc, end, frame, v;
	int w;
	s64 off;
	Rel *r;
	Name *n;
	int i;

	if(s->size == 0){
		prog(ATEXT, mem(s->sym, 0, NOPROF | (s->weak ? DUPOK : 0)), con(0));
		prog(ABYTE, con(0x0f), none());	/* UD2 */
		prog(ABYTE, con(0x0b), none());
		return;
	}
	p = elf + s->off;
	/*
	 * If the code starts by making its frame, let TEXT do it: 6l makes
	 * the same instruction, and debuggers learn the size.
	 */
	frame = 0;
	pc = adjsp(p, s->size, 0xec, &frame);
	if(frame%8 != 0){
		frame = 0;
		pc = 0;
	}
	setline(s, 0);
	prog(ATEXT, mem(s->sym, 0, NOPROF | (s->weak ? DUPOK : 0)), con(frame));
	for(i = 0; i < s->nrel; i++){
		r = &s->rel[i];
		n = target(r, &off, s->sym->name);
		if(n == NULL)
			continue;
		if(r->off < pc || r->off+4 > s->size){
			error(s->sym->name, "bad relocation");
			return;
		}
		switch(r->type){
		case R_X86_64_PC32:
		case R_X86_64_PLT32:
			if(r->off == pc || p[r->off-1] != 0xe8 || off != -4){
				error(s->sym->name, "a PC-relative address "
					"other than a call");
				return;
			}
			raw(s, pc, r->off-1);
			setline(s, r->off-1);
			prog(ACALL, none(), mem(n, 0, 0));
			pc = r->off+4;
			break;
		case R_X86_64_32:
		case R_X86_64_32S:
			raw(s, pc, r->off);
			prog(ALONG, addrof(n, off), none());
			pc = r->off+4;
			break;
		case R_X86_64_64:
			raw(s, pc, r->off);
			prog(AQUAD, addrof(n, off), none());
			pc = r->off+8;
			break;
		default:
			error(s->sym->name, "unknown relocation");
			return;
		}
	}
	/*
	 * A real RET tells 6l that control does not run into the next
	 * TEXT.  It is the function's own if it ends in one.
	 */
	end = s->size;
	if(end > pc && p[end-1] == 0xc3){
		if(frame == 0)
			end--;
		else{
			w = frame < 0x80 ? 4 : 7;
			if(end-1-pc >= (u64)w
			&& adjsp(p+end-1-w, w, 0xc4, &v) == w && v == frame)
				end -= w+1;
		}
	}
	raw(s, pc, end);
	setline(s, end < s->size ? end : s->size-1);
	prog(ARET, none(), none());
}

static void
data(Sect *s)
{
	uchar *p, buf[8];
	u64 o, stop;
	s64 off;
	Addr a;
	Rel *r, *e;
	Name *n;
	int w;

	/* a zero ends a table of constructors */
	prog(AGLOBL, mem(s->sym, 0, NOPROF | (s->weak ? DUPOK : 0)),
		con(s->type == SHT_INIT_ARRAY ? s->size+8 : s->size));
	if(s->type == SHT_NOBITS)
		return;
	p = elf + s->off;
	r = s->rel;
	e = r + s->nrel;
	for(o = 0; o < s->size;){
		if(r < e && r->off == o){
			n = target(r, &off, s->sym->name);
			w = r->type == R_X86_64_64 ? 8 : 4;
			if(r->type != R_X86_64_64 && r->type != R_X86_64_32
			&& r->type != R_X86_64_32S){
				error(s->sym->name, "unknown relocation in data");
				return;
			}
			if(n != NULL)
				prog(ADATA, mem(s->sym, o, w), addrof(n, off));
			o += w;
			r++;
			continue;
		}
		stop = r < e ? r->off : s->size;
		if(stop < o || stop > s->size){
			error(s->sym->name, "bad relocation");
			return;
		}
		w = stop-o < 8 ? stop-o : 8;
		memset(buf, 0, sizeof buf);
		memcpy(buf, p+o, w);
		/* data is zero unless said otherwise */
		if(memcmp(buf, "\0\0\0\0\0\0\0\0", 8) != 0){
			a = none();
			a.type = D_SCONST;
			a.scon = buf;
			prog(ADATA, mem(s->sym, o, w), a);
		}
		o += w;
	}
}

/*
 * A path, a component at a time, as 6c writes it.  The first one also
 * tells libmach that this is a .6.
 */
static void
history(char *path, u32 at, s64 offset)
{
	char *p, *q, cwd[4096];
	int n;

	if(path != NULL && path[0] != '/' && offset == 0
	&& getcwd(cwd, sizeof cwd) != NULL){
		p = emalloc(strlen(cwd)+1+strlen(path)+1);
		sprintf(p, "%s/%s", cwd, path);
		path = p;
	}
	line = at;
	for(p = path; p != NULL && *p != 0; p = q){
		q = strchr(p, '/');
		n = q != NULL ? q-p : (int)strlen(p);
		if(q != NULL){
			if(n == 0)
				n = 1;		/* the leading / */
			q++;
		}
		put(ANAME, 2);
		put(D_FILE, 1);
		put(1, 1);
		fputc('<', out);
		fwrite(p, 1, n, out);
		fputc(0, out);
	}
	prog(AHISTORY, none(), offset != 0 ? con(offset) : none());
}

/*
 * Lines are numbered through all the files, and the history says which
 * file starts and ends at which number.  Write it as if the main file
 * included the others at its end.
 */
static void
lines(char *name)
{
	int i, m;
	u32 n;

	m = 0;
	for(i = 1; i <= nfile; i++)
		if(strcmp(files[i].name, name) == 0){
			m = i;
			break;
		}
	history(name, 1, 0);
	n = 2;
	if(m != 0){
		files[m].base = 1;
		n += files[m].max;
	}
	for(i = 1; i <= nfile; i++){
		if(i == m || files[i].max == 0)
			continue;
		files[i].base = n;
		history(files[i].name, n, 0);
		n += files[i].max + 1;
		history(NULL, n, 0);
		n++;
	}
	history(NULL, n, 0);
	line = 1;
}

static u64
uleb(u64 *p)
{
	u64 v;
	int c, sh;

	v = 0;
	sh = 0;
	do{
		c = get((*p)++, 1);
		if(sh < 64)
			v |= (u64)(c&0x7f) << sh;
		sh += 7;
	}while(c & 0x80);
	return v;
}

static s64
sleb(u64 *p)
{
	u64 v;
	int c, sh;

	v = 0;
	sh = 0;
	do{
		c = get((*p)++, 1);
		if(sh < 64)
			v |= (u64)(c&0x7f) << sh;
		sh += 7;
	}while(c & 0x80);
	if(sh < 64 && (c & 0x40))
		v |= ~0ULL << sh;
	return v;
}

static char*
cstr(u64 *p)
{
	char *s;

	s = (char*)elf + *p;
	while(get((*p)++, 1) != 0)
		;
	return s;
}

static void
addline(Sect *s, u64 off, u64 file, u32 ln)
{
	Line *l;

	if(s == NULL)
		return;
	if((s->nline & (s->nline-1)) == 0){	/* full at powers of two */
		s->line = realloc(s->line, (s->nline ? 2*s->nline : 1)
			* sizeof *s->line);
		if(s->line == NULL)
			fatal("out of memory");
	}
	if(file > (u64)nfile)
		file = 0;
	l = &s->line[s->nline++];
	l->off = off;
	l->file = file;
	l->line = ln;
	if(ln > files[file].max)
		files[file].max = ln;
}

/* read .debug_line: one unit of DWARF 4, which is what the driver asks for */
static void
debugline(Sect *dl)
{
	u64 p, start, end, prog, addr, file;
	s64 add;
	u32 ln;
	int i, n, op, minlen, base, range, opbase, nargs[256], ndir, pass;
	char **dirs, *s;
	Sect *cur;
	Sym *y;

	start = dl->off;
	end = start + 4 + get(start, 4);
	if(get(start, 4) >= 0xfffffff0 || get(start+4, 2) != 4){
		error(".debug_line", "not DWARF 4");
		return;
	}
	prog = start + 10 + get(start+6, 4);
	minlen = get(start+10, 1);
	base = (signed char)get(start+13, 1);
	range = get(start+14, 1);
	opbase = get(start+15, 1);
	if(range == 0 || opbase == 0){
		error(".debug_line", "bad header");
		return;
	}
	p = start + 16;
	for(i = 1; i < opbase; i++)
		nargs[i] = get(p++, 1);

	/* the first pass counts */
	start = p;
	dirs = NULL;
	for(pass = 0; pass < 2; pass++){
		p = start;
		for(ndir = 1; *(s = cstr(&p)) != 0; ndir++)
			if(pass)
				dirs[ndir] = s;
		for(nfile = 0; *(s = cstr(&p)) != 0;){
			nfile++;
			i = uleb(&p);
			uleb(&p);
			uleb(&p);
			if(!pass)
				continue;
			if(i > 0 && i < ndir && *s != '/'){
				files[nfile].name = emalloc(strlen(dirs[i])
					+ 1 + strlen(s) + 1);
				sprintf(files[nfile].name, "%s/%s", dirs[i], s);
			}else
				files[nfile].name = s;
		}
		if(!pass){
			dirs = emalloc(ndir * sizeof *dirs);
			files = emalloc((nfile+1) * sizeof *files);
		}
	}

	cur = NULL;
	addr = 0;
	file = 1;
	ln = 1;
	for(p = prog; p < end;){
		op = get(p++, 1);
		if(op >= opbase){
			op -= opbase;
			addr += (u64)(op/range) * minlen;
			ln += base + op%range;
			addline(cur, addr, file, ln);
			continue;
		}
		switch(op){
		case 0:				/* extended */
			n = uleb(&p);
			op = get(p, 1);
			if(op == 1){		/* end_sequence */
				cur = NULL;
				addr = 0;
				file = 1;
				ln = 1;
			}else if(op == 2){	/* set_address */
				cur = NULL;
				addr = 0;
				for(i = 0; i < dl->nrel; i++)
					if(dl->off+dl->rel[i].off == p+1){
						y = &syms[dl->rel[i].sym];
						if(y->shndx != 0
						&& y->shndx < (u32)nsect)
							cur = &sects[y->shndx];
						addr = y->value+dl->rel[i].add;
						break;
					}
			}
			p += n;
			break;
		case 1:				/* copy */
			addline(cur, addr, file, ln);
			break;
		case 2:				/* advance_pc */
			addr += uleb(&p) * minlen;
			break;
		case 3:				/* advance_line */
			add = sleb(&p);
			ln += add;
			break;
		case 4:				/* set_file */
			file = uleb(&p);
			break;
		case 8:				/* const_add_pc */
			addr += (u64)((255-opbase)/range) * minlen;
			break;
		case 9:				/* fixed_advance_pc */
			addr += get(p, 2);
			p += 2;
			break;
		default:
			for(i = 0; i < nargs[op]; i++)
				uleb(&p);
			break;
		}
	}
}

/* #pragma lib: 6l loads the library when offset is -1 */
static void
libs(void)
{
	int i;
	u64 o;

	for(i = 1; i < nsect; i++)
		if(sects[i].type == SHT_LLVM_DEPENDENT_LIBRARIES)
			for(o = 0; o < sects[i].size; o += strlen(str(i, o)) + 1)
				history(str(i, o), 1, -1);
}

static void
readfile(char *name)
{
	FILE *f;
	size_t n, max;

	f = fopen(name, "rb");
	if(f == NULL)
		fatal("cannot open");
	max = 1<<20;
	elf = emalloc(max);
	while((n = fread(elf+elflen, 1, max-elflen, f)) > 0){
		elflen += n;
		if(elflen == max){
			max *= 2;
			elf = realloc(elf, max);
			if(elf == NULL)
				fatal("out of memory");
		}
	}
	if(ferror(f))
		fatal("read error");
	fclose(f);
}

int
main(int argc, char **argv)
{
	char *name;
	int i;
	Sect *s;
	Sym *y;

	name = NULL;
	if(argc > 2 && strcmp(argv[1], "-n") == 0){
		name = argv[2];
		argc -= 2;
		argv += 2;
	}
	if(argc != 3){
		fprintf(stderr, "usage: elf2obj [-n name] in.o out.6\n");
		return 1;
	}
	infile = argv[1];
	readfile(infile);
	readelf();
	names();
	for(i = 1; i < nsect; i++)
		if(strcmp(sects[i].name, ".debug_line") == 0
		&& sects[i].size != 0)
			debugline(&sects[i]);
	if(errors)
		return 1;

	out = fopen(argv[2], "wb");
	if(out == NULL){
		fprintf(stderr, "elf2obj: cannot create %s\n", argv[2]);
		return 1;
	}
	lines(name != NULL && *name != 0 ? name : infile);
	libs();
	for(i = 1; i < nsect; i++){
		s = &sects[i];
		if(!wanted(s))
			continue;
		if(s->nrel > 1)
			qsort(s->rel, s->nrel, sizeof *s->rel, relcmp);
		if(s->flags & SHF_EXECINSTR)
			text(s);
		else
			data(s);
	}
	for(i = 1; i < nsym; i++){
		y = &syms[i];
		if(y->shndx == SHN_COMMON && y->sym != NULL)
			prog(AGLOBL, mem(y->sym, 0, NOPROF), con(y->size));
	}
	prog(AEND, none(), none());
	if(fclose(out) != 0){
		fprintf(stderr, "elf2obj: write error on %s\n", argv[2]);
		errors++;
	}
	if(errors){
		remove(argv[2]);
		return 1;
	}
	return 0;
}
