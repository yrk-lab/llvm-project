/*
 * ISO C ctype.h as functions, for the "C" locale (ASCII).  Plan 9's
 * ctype.h has macros of the same names, so it is not included;
 * tolower and toupper are libc's.
 */
#include <u.h>
#include <libc.h>

int
isupper(int c)
{
	return c >= 'A' && c <= 'Z';
}

int
islower(int c)
{
	return c >= 'a' && c <= 'z';
}

int
isalpha(int c)
{
	return isupper(c) || islower(c);
}

int
isdigit(int c)
{
	return c >= '0' && c <= '9';
}

int
isalnum(int c)
{
	return isalpha(c) || isdigit(c);
}

int
isxdigit(int c)
{
	return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

int
isblank(int c)
{
	return c == ' ' || c == '\t';
}

int
isspace(int c)
{
	return c == ' ' || (c >= '\t' && c <= '\r');
}

int
iscntrl(int c)
{
	return (c >= 0 && c < ' ') || c == 0x7F;
}

int
isprint(int c)
{
	return c >= ' ' && c < 0x7F;
}

int
isgraph(int c)
{
	return c > ' ' && c < 0x7F;
}

int
ispunct(int c)
{
	return isgraph(c) && !isalnum(c);
}
