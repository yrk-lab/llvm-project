/*
 * elf2aout: turn a static ELF executable linked by ld.lld with
 * plan9/lib/<arch>.ld into a Plan 9 a.out(6).
 *
 * Usage: elf2aout [-s] in.elf out
 *	-s	leave out the symbol table
 *
 * The ELF must have its text (code, read-only data, init_array)
 * in loadable segments starting at the a.out text address (just
 * past the header), and its data and bss in one loadable segment
 * starting on the system's data alignment after the text.  Gaps
 * between text segments are filled with zeros.
 *
 * Plain C over stdio, so it builds with any host compiler and,
 * with clang and APE, on Plan 9.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

typedef unsigned char uchar;
typedef unsigned long long u64;

enum {
	EM_386 = 3,
	EM_ARM = 40,
	EM_X86_64 = 62,
	EM_AARCH64 = 183,

	PT_LOAD = 1,
	PT_INTERP = 3,
	PT_DYNAMIC = 2,

	SHT_SYMTAB = 2,

	STB_LOCAL = 0,
	STB_GLOBAL = 1,
	STB_WEAK = 2,
	STT_NOTYPE = 0,
	STT_OBJECT = 1,
	STT_FUNC = 2,
	SHN_UNDEF = 0,
	SHN_ABS = 0xfff1,

	HDR_MAGIC = 0x8000,
};

#define MAGIC(f, b)	((f)|((((4*(b))+0)*(b))+7))

typedef struct Arch Arch;
struct Arch {
	int machine;
	int is64;
	unsigned long magic;
	u64 utzero;
	u64 dalign;	/* data segment alignment in the kernel */
};

static Arch arches[] = {
	{ EM_X86_64,	1, MAGIC(HDR_MAGIC, 26), 0x200000, 0x200000 },	/* S_MAGIC */
	{ EM_AARCH64,	1, MAGIC(HDR_MAGIC, 28), 0x10000, 0x10000 },	/* R_MAGIC */
	{ EM_386,	0, MAGIC(0, 11), 0x1000, 0x1000 },	/* I_MAGIC */
	{ EM_ARM,	0, MAGIC(0, 20), 0x1000, 0x1000 },	/* E_MAGIC */
};

typedef struct Seg Seg;
struct Seg {
	u64 vaddr;
	u64 off;
	u64 filesz;
	u64 memsz;
	int flags;
};

static uchar *elf;
static long elflen;
static int is64;
static char *argv0 = "elf2aout";

static void
fatal(char *fmt, char *a)
{
	fprintf(stderr, "%s: ", argv0);
	fprintf(stderr, fmt, a);
	fprintf(stderr, "\n");
	exit(1);
}

static u64
get(u64 off, int n)
{
	u64 v;
	int i;

	if(off+n > (u64)elflen)
		fatal("%s: truncated ELF", "input");
	v = 0;
	for(i = n-1; i >= 0; i--)
		v = v<<8 | elf[off+i];
	return v;
}

/* fields that are 4 bytes in ELF32 and 8 in ELF64 */
static u64
getword(u64 off)
{
	return get(off, is64 ? 8 : 4);
}

static void
putbe(FILE *f, u64 v, int n)
{
	int i;

	for(i = n-1; i >= 0; i--)
		fputc((int)(v>>(8*i)) & 0xff, f);
}

static void
putzeros(FILE *f, u64 n)
{
	while(n-- > 0)
		fputc(0, f);
}

static int
cmpseg(const void *a, const void *b)
{
	const Seg *x = a, *y = b;

	if(x->vaddr < y->vaddr)
		return -1;
	return x->vaddr > y->vaddr;
}

/* Plan 9 symbol type letter for an ELF symbol, 0 to leave it out */
static int
symtype(int info, u64 value, u64 etext, u64 edata)
{
	int bind, type, c;

	bind = info>>4;
	type = info&0xf;
	if(type != STT_FUNC && type != STT_OBJECT && type != STT_NOTYPE)
		return 0;
	if(value < etext)
		c = 'T';
	else if(value < edata)
		c = 'D';
	else
		c = 'B';
	if(bind == STB_LOCAL)
		c += 'a'-'A';
	return c;
}

static u64
writesyms(FILE *f, u64 etext, u64 edata)
{
	u64 shoff, shnum, shentsize, sh, symoff, symsz, entsz, stroff, link;
	u64 i, j, name, value, n;
	int shndx, info, c, vsize;
	char *s;

	shoff = getword(is64 ? 0x28 : 0x20);
	shentsize = get(is64 ? 0x3a : 0x2e, 2);
	shnum = get(is64 ? 0x3c : 0x30, 2);
	vsize = is64 ? 8 : 4;
	n = 0;
	for(i = 0; i < shnum; i++){
		sh = shoff + i*shentsize;
		if(get(sh+4, 4) != SHT_SYMTAB)
			continue;
		symoff = getword(sh + (is64 ? 0x18 : 0x10));
		symsz = getword(sh + (is64 ? 0x20 : 0x14));
		link = get(sh + (is64 ? 0x28 : 0x18), 4);
		entsz = getword(sh + (is64 ? 0x38 : 0x24));
		stroff = getword(shoff + link*shentsize + (is64 ? 0x18 : 0x10));
		for(j = 0; j+entsz <= symsz; j += entsz){
			name = get(symoff+j, 4);
			if(is64){
				info = elf[symoff+j+4];
				shndx = get(symoff+j+6, 2);
				value = get(symoff+j+8, 8);
			}else{
				value = get(symoff+j+4, 4);
				info = elf[symoff+j+12];
				shndx = get(symoff+j+14, 2);
			}
			if(name == 0 || shndx == SHN_UNDEF || shndx == SHN_ABS)
				continue;
			s = (char*)elf + stroff + name;
			if(s[0] == '.' || s[0] == '$')
				continue;	/* assembler locals, mapping symbols */
			c = symtype(info, value, etext, edata);
			if(c == 0)
				continue;
			putbe(f, value, vsize);
			fputc(c | 0x80, f);
			fputs(s, f);
			fputc(0, f);
			n += vsize + 1 + strlen(s) + 1;
		}
	}
	return n;
}

int
main(int argc, char **argv)
{
	FILE *f;
	Arch *a;
	Seg seg[16];
	int nseg, i, machine, sflag, nphdr;
	u64 phoff, phentsize, ph, entry, textstart, etext, tpos, dbase, edata;
	u64 textsz, datasz, bsssz, syms;
	Seg *d;

	sflag = 0;
	if(argc > 1 && strcmp(argv[1], "-s") == 0){
		sflag = 1;
		argc--;
		argv++;
	}
	if(argc != 3){
		fprintf(stderr, "usage: %s [-s] in.elf out\n", argv0);
		return 1;
	}

	f = fopen(argv[1], "rb");
	if(f == NULL)
		fatal("cannot open %s", argv[1]);
	fseek(f, 0, SEEK_END);
	elflen = ftell(f);
	fseek(f, 0, SEEK_SET);
	elf = malloc(elflen);
	if(elf == NULL || fread(elf, 1, elflen, f) != (size_t)elflen)
		fatal("cannot read %s", argv[1]);
	fclose(f);

	if(elflen < 52 || memcmp(elf, "\177ELF", 4) != 0)
		fatal("%s: not ELF", argv[1]);
	if(elf[5] != 1)
		fatal("%s: not little-endian", argv[1]);
	is64 = elf[4] == 2;
	if(get(16, 2) != 2)
		fatal("%s: not a static executable (ET_EXEC)", argv[1]);
	machine = get(18, 2);
	a = NULL;
	for(i = 0; i < (int)(sizeof arches/sizeof arches[0]); i++)
		if(arches[i].machine == machine)
			a = &arches[i];
	if(a == NULL || a->is64 != is64)
		fatal("%s: unsupported machine", argv[1]);

	entry = getword(24);
	phoff = getword(is64 ? 0x20 : 0x1c);
	phentsize = get(is64 ? 0x36 : 0x2a, 2);
	nphdr = get(is64 ? 0x38 : 0x2c, 2);
	nseg = 0;
	for(i = 0; i < nphdr; i++){
		ph = phoff + i*phentsize;
		switch(get(ph, 4)){
		case PT_INTERP:
		case PT_DYNAMIC:
			fatal("%s: dynamic executable", argv[1]);
		case PT_LOAD:
			if(nseg == (int)(sizeof seg/sizeof seg[0]))
				fatal("%s: too many segments", argv[1]);
			if(is64){
				seg[nseg].flags = get(ph+4, 4);
				seg[nseg].off = get(ph+8, 8);
				seg[nseg].vaddr = get(ph+16, 8);
				seg[nseg].filesz = get(ph+32, 8);
				seg[nseg].memsz = get(ph+40, 8);
			}else{
				seg[nseg].off = get(ph+4, 4);
				seg[nseg].vaddr = get(ph+8, 4);
				seg[nseg].filesz = get(ph+16, 4);
				seg[nseg].memsz = get(ph+20, 4);
				seg[nseg].flags = get(ph+24, 4);
			}
			if(seg[nseg].memsz != 0)
				nseg++;
			break;
		}
	}
	if(nseg < 2)
		fatal("%s: want text and data segments", argv[1]);
	qsort(seg, nseg, sizeof seg[0], cmpseg);

	/*
	 * The last segment is data+bss; everything before it is text.
	 * Text must start just past the header and have no bss.
	 */
	textstart = a->utzero + (is64 ? 40 : 32);
	/* the first section's alignment may leave a gap after the header */
	if(seg[0].vaddr < textstart || seg[0].vaddr >= textstart+a->dalign)
		fatal("%s: text does not start just past the a.out header", argv[1]);
	d = &seg[nseg-1];
	for(i = 0; i < nseg-1; i++)
		if(seg[i].filesz != seg[i].memsz)
			fatal("%s: bss in a text segment", argv[1]);
	etext = seg[nseg-2].vaddr + seg[nseg-2].memsz;
	dbase = (etext + a->dalign-1) & ~(a->dalign-1);
	if(d->vaddr != dbase){
		char buf[64];
		sprintf(buf, "%llx, want %llx", d->vaddr, dbase);
		fatal("data segment at %s", buf);
	}
	textsz = etext - textstart;
	datasz = d->filesz;
	bsssz = d->memsz - d->filesz;
	edata = d->vaddr + d->filesz;

	f = fopen(argv[2], "wb");
	if(f == NULL)
		fatal("cannot create %s", argv[2]);
	putbe(f, a->magic, 4);
	putbe(f, textsz, 4);
	putbe(f, datasz, 4);
	putbe(f, bsssz, 4);
	putbe(f, 0, 4);			/* syms, patched below */
	putbe(f, entry, 4);
	putbe(f, 0, 4);			/* spsz */
	putbe(f, 0, 4);			/* pcsz */
	if(is64)
		putbe(f, entry, 8);

	tpos = textstart;
	for(i = 0; i < nseg-1; i++){
		if(seg[i].vaddr < tpos)
			fatal("%s: overlapping text segments", argv[1]);
		putzeros(f, seg[i].vaddr - tpos);
		fwrite(elf + seg[i].off, 1, seg[i].filesz, f);
		tpos = seg[i].vaddr + seg[i].filesz;
	}
	fwrite(elf + d->off, 1, d->filesz, f);

	syms = 0;
	if(!sflag)
		syms = writesyms(f, etext, edata);
	if(syms > 0xffffffffULL)
		fatal("%s: symbol table too big", argv[1]);
	fseek(f, 16, SEEK_SET);
	putbe(f, syms, 4);
	if(ferror(f) || fclose(f) != 0)
		fatal("write error on %s", argv[2]);
	if(chmod(argv[2], 0775) != 0)
		fatal("cannot make %s executable", argv[2]);
	return 0;
}
