/*
 * Classes of Unicode code points.  ASCII and Latin-1 are exact.
 * Above them, the letters of the alphabetic blocks a compiler is
 * likely to meet are letters, with simple case mapping for Latin
 * Extended-A, Greek and Cyrillic; the general punctuation blocks are
 * punctuation; the rest of the assigned planes count as letters, so
 * that identifiers in any script are accepted.
 */
#include <wctype.h>
#include <string.h>
#include <ctype.h>

enum {
	Alpha	= 1<<0,
	Upper	= 1<<1,
	Lower	= 1<<2,
	Digit	= 1<<3,
	Space	= 1<<4,
	Punct	= 1<<5,
	Cntrl	= 1<<6,
	Blank	= 1<<7,
	Xdigit	= 1<<8,
	Print	= 1<<9,
	Graph	= 1<<10,
	Alnum	= 1<<11,
};

static int
classes(wint_t c)
{
	int m;

	if(c < 0x80){
		m = 0;
		if(isalpha(c)) m |= Alpha|Alnum;
		if(isupper(c)) m |= Upper;
		if(islower(c)) m |= Lower;
		if(isdigit(c)) m |= Digit|Alnum;
		if(isspace(c)) m |= Space;
		if(ispunct(c)) m |= Punct;
		if(iscntrl(c)) m |= Cntrl;
		if(c == ' ' || c == '\t') m |= Blank;
		if(isxdigit(c)) m |= Xdigit;
		if(isprint(c)) m |= Print;
		if(isgraph(c)) m |= Graph;
		return m;
	}
	if(c < 0xA0)
		return c == 0x85 ? Cntrl|Space : Cntrl;
	if(c == 0xA0)
		return Print|Space|Blank;
	if(c < 0xC0){
		/* ª and º are letters, µ lower case */
		if(c == 0xAA || c == 0xBA)
			return Alpha|Alnum|Lower|Print|Graph;
		if(c == 0xB5)
			return Alpha|Alnum|Lower|Print|Graph;
		return Punct|Print|Graph;
	}
	if(c == 0xD7 || c == 0xF7)
		return Punct|Print|Graph;
	if(c < 0xDF)
		return Alpha|Alnum|Upper|Print|Graph;
	if(c < 0x100)
		return Alpha|Alnum|Lower|Print|Graph;
	if(c > 0x10FFFF || (c >= 0xD800 && c < 0xE000) || (c & 0xFFFE) == 0xFFFE)
		return 0;
	if(c == 0x1680 || (c >= 0x2000 && c <= 0x2006) || (c >= 0x2008 && c <= 0x200A)
	|| c == 0x205F || c == 0x3000)
		return Space|Blank|Print;
	if(c == 0x2028 || c == 0x2029)
		return Space|Cntrl;
	if(c == 0x2007 || c == 0x202F)
		return Print|Blank;
	if((c >= 0x200B && c <= 0x200F) || (c >= 0x202A && c <= 0x202E)
	|| (c >= 0x2060 && c <= 0x206F) || c == 0xFEFF)
		return Cntrl;
	if((c >= 0x2010 && c < 0x2070) || (c >= 0x2190 && c < 0x2C00)
	|| (c >= 0x2E00 && c < 0x2E80) || (c >= 0x3001 && c < 0x3040)
	|| (c >= 0xFE10 && c < 0xFE70) || (c >= 0xFF01 && c < 0xFF10)
	|| (c >= 0x20A0 && c < 0x2100))
		return Punct|Print|Graph;
	if(c >= 0xFF10 && c <= 0xFF19)
		return Digit|Alnum|Print|Graph;	/* fullwidth digits */
	if(c >= 0xE000 && c < 0xF900)
		return Print|Graph;	/* private use */
	if(towlower(c) != c)
		return Alpha|Alnum|Upper|Print|Graph;
	if(towupper(c) != c)
		return Alpha|Alnum|Lower|Print|Graph;
	return Alpha|Alnum|Print|Graph;
}

wint_t
towupper(wint_t c)
{
	if(c < 0x80)
		return toupper(c);
	if(c == 0xB5)
		return 0x39C;
	if(c == 0xFF)
		return 0x178;
	if(c >= 0xE0 && c <= 0xFE && c != 0xF7)
		return c - 0x20;
	if(c >= 0x100 && c < 0x138 && c != 0x131)
		return c & ~1;
	if(c == 0x131)
		return 'I';
	if(c >= 0x139 && c < 0x149)
		return (c & 1) ? c : c - 1;
	if(c >= 0x14A && c < 0x178)
		return c & ~1;
	if(c == 0x17A || c == 0x17C || c == 0x17E)
		return c - 1;
	if(c >= 0x3B1 && c <= 0x3CB && c != 0x3C2)
		return c - 0x20;
	if(c == 0x3C2)
		return 0x3A3;
	if(c == 0x3AC)
		return 0x386;
	if(c >= 0x3AD && c <= 0x3AF)
		return c - 0x25;
	if(c == 0x3CC)
		return 0x38C;
	if(c == 0x3CD || c == 0x3CE)
		return c - 0x3F;
	if(c >= 0x430 && c < 0x450)
		return c - 0x20;
	if(c >= 0x450 && c < 0x460)
		return c - 0x50;
	if(c >= 0x460 && c < 0x482)
		return c & ~1;
	if(c >= 0x48A && c < 0x4C0)
		return c & ~1;
	if(c >= 0x4D0 && c < 0x530)
		return c & ~1;
	if(c >= 0x561 && c < 0x587)
		return c - 0x30;	/* Armenian */
	if(c >= 0x1E00 && c < 0x1E96)
		return c & ~1;
	if(c >= 0x1EA0 && c < 0x1F00)
		return c & ~1;
	if(c >= 0xFF41 && c <= 0xFF5A)
		return c - 0x20;
	return c;
}

wint_t
towlower(wint_t c)
{
	if(c < 0x80)
		return tolower(c);
	if(c == 0x178)
		return 0xFF;
	if(c >= 0xC0 && c <= 0xDE && c != 0xD7)
		return c + 0x20;
	if(c >= 0x100 && c < 0x138 && c != 0x130)
		return c | 1;
	if(c == 0x130)
		return 'i';
	if(c >= 0x139 && c < 0x149)
		return (c & 1) ? c + 1 : c;
	if(c >= 0x14A && c < 0x178)
		return c | 1;
	if(c == 0x179 || c == 0x17B || c == 0x17D)
		return c + 1;
	if(c >= 0x391 && c <= 0x3AB && c != 0x3A2)
		return c + 0x20;
	if(c == 0x386)
		return 0x3AC;
	if(c >= 0x388 && c <= 0x38A)
		return c + 0x25;
	if(c == 0x38C)
		return 0x3CC;
	if(c == 0x38E || c == 0x38F)
		return c + 0x3F;
	if(c >= 0x410 && c < 0x430)
		return c + 0x20;
	if(c >= 0x400 && c < 0x410)
		return c + 0x50;
	if(c >= 0x460 && c < 0x482)
		return c | 1;
	if(c >= 0x48A && c < 0x4C0)
		return c | 1;
	if(c >= 0x4D0 && c < 0x530)
		return c | 1;
	if(c >= 0x531 && c < 0x557)
		return c + 0x30;
	if(c >= 0x1E00 && c < 0x1E96)
		return c | 1;
	if(c >= 0x1EA0 && c < 0x1F00)
		return c | 1;
	if(c >= 0xFF21 && c <= 0xFF3A)
		return c + 0x20;
	return c;
}

int iswalnum(wint_t c) { return (classes(c) & Alnum) != 0; }
int iswalpha(wint_t c) { return (classes(c) & Alpha) != 0; }
int iswblank(wint_t c) { return (classes(c) & Blank) != 0; }
int iswcntrl(wint_t c) { return (classes(c) & Cntrl) != 0; }
int iswdigit(wint_t c) { return c >= '0' && c <= '9'; }
int iswgraph(wint_t c) { return (classes(c) & Graph) != 0; }
int iswlower(wint_t c) { return (classes(c) & Lower) != 0; }
int iswprint(wint_t c) { return (classes(c) & Print) != 0; }
int iswpunct(wint_t c) { return (classes(c) & Punct) != 0; }
int iswspace(wint_t c) { return (classes(c) & Space) != 0; }
int iswupper(wint_t c) { return (classes(c) & Upper) != 0; }
int iswxdigit(wint_t c) { return c < 0x80 && isxdigit(c); }

static struct {
	char	*name;
	int	mask;
} names[] = {
	"alnum",	Alnum,
	"alpha",	Alpha,
	"blank",	Blank,
	"cntrl",	Cntrl,
	"digit",	Digit,
	"graph",	Graph,
	"lower",	Lower,
	"print",	Print,
	"punct",	Punct,
	"space",	Space,
	"upper",	Upper,
	"xdigit",	Xdigit,
};

wctype_t
wctype(const char *name)
{
	int i;

	for(i = 0; i < sizeof names / sizeof names[0]; i++)
		if(strcmp(name, names[i].name) == 0)
			return names[i].mask;
	return 0;
}

int
iswctype(wint_t c, wctype_t t)
{
	if(t == Digit)
		return iswdigit(c);
	if(t == Xdigit)
		return iswxdigit(c);
	return (classes(c) & t) != 0;
}

wctrans_t
wctrans(const char *name)
{
	if(strcmp(name, "tolower") == 0)
		return 1;
	if(strcmp(name, "toupper") == 0)
		return 2;
	return 0;
}

wint_t
towctrans(wint_t c, wctrans_t t)
{
	if(t == 1)
		return towlower(c);
	if(t == 2)
		return towupper(c);
	return c;
}

/* one locale */
int iswalnum_l(wint_t c, locale_t l) { return iswalnum(c); }
int iswalpha_l(wint_t c, locale_t l) { return iswalpha(c); }
int iswblank_l(wint_t c, locale_t l) { return iswblank(c); }
int iswcntrl_l(wint_t c, locale_t l) { return iswcntrl(c); }
int iswdigit_l(wint_t c, locale_t l) { return iswdigit(c); }
int iswgraph_l(wint_t c, locale_t l) { return iswgraph(c); }
int iswlower_l(wint_t c, locale_t l) { return iswlower(c); }
int iswprint_l(wint_t c, locale_t l) { return iswprint(c); }
int iswpunct_l(wint_t c, locale_t l) { return iswpunct(c); }
int iswspace_l(wint_t c, locale_t l) { return iswspace(c); }
int iswupper_l(wint_t c, locale_t l) { return iswupper(c); }
int iswxdigit_l(wint_t c, locale_t l) { return iswxdigit(c); }
int iswctype_l(wint_t c, wctype_t t, locale_t l) { return iswctype(c, t); }
wint_t towlower_l(wint_t c, locale_t l) { return towlower(c); }
wint_t towupper_l(wint_t c, locale_t l) { return towupper(c); }
