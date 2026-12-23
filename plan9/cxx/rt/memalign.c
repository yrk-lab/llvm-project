/*
 * malloc for C++: libc's takes a 32-bit size, these refuse a larger one.
 * An over-aligned new allocates with posix_memalign, on libc's
 * mallocalign; free releases it.
 */
#include <u.h>
#include <libc.h>

#define Maxsize	(0xffffffffULL - 4096)

void*
__cxx_malloc(usize n)
{
	return n > Maxsize ? nil : malloc(n);
}

void*
__cxx_calloc(usize n, usize size)
{
	if(size != 0 && n > Maxsize/size)
		return nil;
	return mallocz(n*size, 1);
}

void*
__cxx_realloc(void *p, usize n)
{
	return n > Maxsize ? nil : realloc(p, n);
}

int
posix_memalign(void **p, usize a, usize size)
{
	*p = size > Maxsize ? nil : mallocalign(size, a, 0, 0);
	return *p == nil ? 12 : 0;	/* ENOMEM */
}
