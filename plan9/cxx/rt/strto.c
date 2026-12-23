/*
 * ISO strtol and friends: the native ones saturate on overflow but
 * leave errno alone, and C++ (std::stoi) needs ERANGE.  include/stdlib.h
 * names these for the ISO ones.
 */
#include <u.h>
#include <libc.h>

enum { ERANGE = 34 };
extern int *__errno(void);

static int
digit(int c, int base)
{
	int d;

	if(c >= '0' && c <= '9')
		d = c - '0';
	else if(c >= 'a' && c <= 'z')
		d = c - 'a' + 10;
	else if(c >= 'A' && c <= 'Z')
		d = c - 'A' + 10;
	else
		return -1;
	return d < base ? d : -1;
}

/* the magnitude, saturated at max; *neg and *over say how it went */
static uvlong
conv(char *s, char **e, int base, uvlong max, int *neg, int *over)
{
	char *p, *start;
	uvlong v;
	int d, any;

	p = s;
	while(*p == ' ' || (*p >= '\t' && *p <= '\r'))
		p++;
	*neg = 0;
	if(*p == '-' || *p == '+')
		*neg = *p++ == '-';
	if((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') && digit(p[2], 16) >= 0){
		p += 2;
		base = 16;
	}else if(base == 0)
		base = *p == '0' ? 8 : 10;
	start = p;
	v = 0;
	any = 0;
	*over = 0;
	for(; (d = digit(*p, base)) >= 0; p++){
		any = 1;
		if(v > (max - d) / base)
			*over = 1;
		else
			v = v*base + d;
	}
	USED(start);
	if(e != nil)
		*e = any ? p : s;
	return *over ? max : v;
}

vlong
__cxx_strtoll(char *s, char **e, int base)
{
	uvlong v;
	int neg, over;

	v = conv(s, e, base, (uvlong)1<<63, &neg, &over);
	if(!neg && v == (uvlong)1<<63){
		over = 1;
		v--;
	}
	if(over)
		*__errno() = ERANGE;
	return neg ? -(vlong)v : (vlong)v;
}

uvlong
__cxx_strtoull(char *s, char **e, int base)
{
	uvlong v;
	int neg, over;

	v = conv(s, e, base, ~0ULL, &neg, &over);
	if(over){
		*__errno() = ERANGE;
		return ~0ULL;
	}
	return neg ? -v : v;
}

long
__cxx_strtol(char *s, char **e, int base)
{
	uvlong v;
	int neg, over;

	v = conv(s, e, base, (uvlong)1<<31, &neg, &over);
	if(!neg && v == (uvlong)1<<31){
		over = 1;
		v--;
	}
	if(over)
		*__errno() = ERANGE;
	return neg ? -(long)v : (long)v;
}

ulong
__cxx_strtoul(char *s, char **e, int base)
{
	uvlong v;
	int neg, over;

	v = conv(s, e, base, 0xFFFFFFFFULL, &neg, &over);
	if(over){
		*__errno() = ERANGE;
		return ~0UL;
	}
	return neg ? -(ulong)v : (ulong)v;
}
