/*
 * C99 vsscanf, as APE's sscanf
 */
#include "iolib.h"

int
vsscanf(const char *s, const char *fmt, va_list args)
{
	FILE *f;
	int n;

	f = _IO_sopenr(s);
	n = vfscanf(f, fmt, args);
	_IO_sclose(f);
	return n;
}
