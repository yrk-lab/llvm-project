/*
 * POSIX 2008 locale objects for APE, which has only setlocale: one
 * locale, "C" (UTF-8 text, as everywhere on Plan 9), behind every
 * locale_t.  Enough for libc++.
 */
#include <locale.h>
#include <langinfo.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <errno.h>

struct __locale {
	int dummy;
};
static struct __locale clocale;

locale_t
newlocale(int mask, const char *name, locale_t base)
{
	if(name == 0 || (strcmp(name, "C") != 0 && strcmp(name, "POSIX") != 0 &&
	   strcmp(name, "") != 0 && strcmp(name, "C.UTF-8") != 0)){
		errno = ENOENT;
		return 0;
	}
	return &clocale;
}

locale_t
duplocale(locale_t l)
{
	return &clocale;
}

void
freelocale(locale_t l)
{
}

locale_t
uselocale(locale_t l)
{
	return LC_GLOBAL_LOCALE;
}

char*
nl_langinfo(nl_item item)
{
	switch(item){
	case CODESET:	return "UTF-8";
	case RADIXCHAR:	return ".";
	case THOUSEP:	return "";
	case D_T_FMT:	return "%a %b %e %H:%M:%S %Y";
	case D_FMT:	return "%m/%d/%y";
	case T_FMT:	return "%H:%M:%S";
	case T_FMT_AMPM:	return "%I:%M:%S %p";
	case AM_STR:	return "AM";
	case PM_STR:	return "PM";
	case YESEXPR:	return "^[yY]";
	case NOEXPR:	return "^[nN]";
	}
	return "";
}

char*
nl_langinfo_l(nl_item item, locale_t l)
{
	return nl_langinfo(item);
}

int
strcoll_l(const char *a, const char *b, locale_t l)
{
	return strcoll(a, b);
}

size_t
strxfrm_l(char *d, const char *s, size_t n, locale_t l)
{
	return strxfrm(d, s, n);
}

int
toupper_l(int c, locale_t l)
{
	return toupper(c);
}

int
tolower_l(int c, locale_t l)
{
	return tolower(c);
}

size_t
strftime_l(char *s, size_t n, const char *fmt, const struct tm *tm, locale_t l)
{
	return strftime(s, n, fmt, tm);
}
