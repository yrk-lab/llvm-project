/* vasprintf and asprintf (BSD, GNU) over APE's vsnprintf */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

int
vasprintf(char **sp, const char *fmt, va_list arg)
{
	va_list a;
	int n;
	char *s;

	va_copy(a, arg);
	n = vsnprintf(NULL, 0, fmt, a);
	va_end(a);
	if(n < 0)
		return -1;
	s = malloc(n + 1);
	if(s == NULL)
		return -1;
	vsnprintf(s, n + 1, fmt, arg);
	*sp = s;
	return n;
}

int
asprintf(char **sp, const char *fmt, ...)
{
	va_list arg;
	int n;

	va_start(arg, fmt);
	n = vasprintf(sp, fmt, arg);
	va_end(arg);
	return n;
}
