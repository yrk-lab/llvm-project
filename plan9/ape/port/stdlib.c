/*
 * C99, C11 and POSIX parts of stdlib.h that APE lacks.
 * Aligned allocation lives in port/malloc.c.
 */
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

long long
llabs(long long a)
{
	return a < 0 ? -a : a;
}

lldiv_t
lldiv(long long n, long long d)
{
	lldiv_t r;

	r.quot = n / d;
	r.rem = n % d;
	return r;
}

float
strtof(const char *s, char **e)
{
	return strtod(s, e);
}

long double
strtold(const char *s, char **e)
{
	return strtod(s, e);	/* long double is double */
}

void
_Exit(int status)
{
	_exit(status);
}

int
setenv(const char *name, const char *value, int overwrite)
{
	char *s;
	size_t n, v;

	if(name == 0 || *name == 0 || strchr(name, '=') != 0){
		errno = EINVAL;
		return -1;
	}
	if(!overwrite && getenv(name) != 0)
		return 0;
	n = strlen(name);
	v = strlen(value);
	s = malloc(n + 1 + v + 1);
	if(s == 0)
		return -1;
	memcpy(s, name, n);
	s[n] = '=';
	memcpy(s + n + 1, value, v + 1);
	return putenv(s);
}

int
unsetenv(const char *name)
{
	return setenv(name, "", 1);
}
